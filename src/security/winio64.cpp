#include "winio64.hpp"
#include <winsvc.h>
#include <cstring>

namespace fs = std::filesystem;

namespace j4va {

WinIo64Driver::~WinIo64Driver() {
    unload();
}

Result<void> WinIo64Driver::load(const fs::path& sysPath) {
    if (!fs::exists(sysPath))
        return Result<void>::err(ERROR_FILE_NOT_FOUND,
            "WinIO64.sys not found: " + sysPath.string());

    stopService();
    Sleep(300);

    if (!startService(sysPath))
        return Result<void>::err(Error::lastWin32("Failed to start WinIO64 service"));
    serviceCreated_ = true;

    HANDLE h = CreateFileA(DEVICE_LINK,
                           GENERIC_READ | GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        stopService();
        serviceCreated_ = false;
        return Result<void>::err(Error::lastWin32("CreateFile(WinIo) failed"));
    }
    device_.reset(h);

    return Result<void>::ok();
}

Result<uint64_t> WinIo64Driver::mapPhysical(uint64_t physAddr, uint64_t size) {
    if (!device_)
        return Result<uint64_t>::err(ERROR_INVALID_HANDLE, "WinIO device not open");

    WinioPacket pkt{};
    pkt.phys_address = physAddr;
    pkt.size = size;
    DWORD bytes;

    if (!DeviceIoControl(device_.get(), IOCTL_MAP,
                         &pkt, sizeof(pkt), &pkt, sizeof(pkt), &bytes, nullptr))
        return Result<uint64_t>::err(Error::lastWin32("WinIO map IOCTL failed"));

    return Result<uint64_t>::ok(pkt.phys_linear);
}

bool WinIo64Driver::unmapPhysical(uint64_t /*physAddr*/, uint64_t /*size*/,
                                   uint64_t /*physHandle*/, uint64_t /*physLinear*/,
                                   uint64_t /*physSection*/) {
    if (!device_) return false;

    WinioPacket pkt{};
    DWORD bytes;
    return DeviceIoControl(device_.get(), IOCTL_UNMAP,
                           &pkt, sizeof(pkt), nullptr, 0, &bytes, nullptr) != FALSE;
}

Result<bool> WinIo64Driver::readPhysical(uint64_t addr, void* buf, uint64_t size) {
    WinioPacket pkt{};
    pkt.phys_address = addr;
    pkt.size = size;

    auto mapResult = mapPhysical(addr, size);
    if (mapResult.isErr())
        return Result<bool>::err(mapResult.error());

    uint64_t linear = mapResult.value();
    if (!linear)
        return Result<bool>::err(ERROR_NOT_SUPPORTED, "WinIO map returned null");

    if (IsBadReadPtr(reinterpret_cast<void*>(linear), static_cast<UINT_PTR>(size))) {
        unmapPhysical(addr, size, pkt.phys_handle, linear, pkt.phys_section);
        return Result<bool>::err(ERROR_NOACCESS, "Bad read pointer from WinIO map");
    }

    memcpy(buf, reinterpret_cast<void*>(linear), static_cast<size_t>(size));
    unmapPhysical(addr, size, pkt.phys_handle, linear, pkt.phys_section);
    return Result<bool>::ok(true);
}

Result<bool> WinIo64Driver::writePhysical(uint64_t addr, const void* buf, uint64_t size) {
    WinioPacket pkt{};
    pkt.phys_address = addr;
    pkt.size = size;

    auto mapResult = mapPhysical(addr, size);
    if (mapResult.isErr())
        return Result<bool>::err(mapResult.error());

    uint64_t linear = mapResult.value();
    if (!linear)
        return Result<bool>::err(ERROR_NOT_SUPPORTED, "WinIO map returned null");

    if (IsBadReadPtr(reinterpret_cast<void*>(linear), static_cast<UINT_PTR>(size))) {
        unmapPhysical(addr, size, pkt.phys_handle, linear, pkt.phys_section);
        return Result<bool>::err(ERROR_NOACCESS, "Bad pointer from WinIO map");
    }

    memcpy(reinterpret_cast<void*>(linear), buf, static_cast<size_t>(size));
    unmapPhysical(addr, size, pkt.phys_handle, linear, pkt.phys_section);
    return Result<bool>::ok(true);
}

Result<uint64_t> WinIo64Driver::findPattern(uint64_t start, uint64_t range,
                                              const unsigned char* pattern,
                                              size_t patternSize) {
    auto* buf = static_cast<unsigned char*>(malloc(static_cast<size_t>(range)));
    if (!buf)
        return Result<uint64_t>::err(ERROR_OUTOFMEMORY, "Failed to allocate pattern scan buffer");

    auto readResult = readPhysical(start, buf, range);
    if (readResult.isErr()) {
        free(buf);
        return Result<uint64_t>::err(readResult.error());
    }

    uint64_t result = 0;
    for (uint64_t i = 0; i < range - patternSize; ++i) {
        bool match = true;
        for (size_t j = 0; j < patternSize; ++j) {
            if (pattern[j] != 0x00 && buf[i + j] != pattern[j]) {
                match = false;
                break;
            }
        }
        if (match) {
            result = start + i;
            break;
        }
    }

    free(buf);

    if (result == 0)
        return Result<uint64_t>::err(ERROR_NOT_FOUND, "Pattern not found in physical memory");
    return Result<uint64_t>::ok(result);
}

void WinIo64Driver::unload() {
    if (device_) {
        device_.reset();
    }
    if (serviceCreated_) {
        stopService();
        serviceCreated_ = false;
    }
}

bool WinIo64Driver::isLoaded() const {
    return static_cast<bool>(device_);
}

bool WinIo64Driver::startService(const fs::path& sysPath) {
    SC_HANDLE scm = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!scm) return false;

    SC_HANDLE old = OpenServiceA(scm, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (old) {
        SERVICE_STATUS ss{};
        ControlService(old, SERVICE_CONTROL_STOP, &ss);
        DeleteService(old);
        CloseServiceHandle(old);
        Sleep(300);
    }

    std::string pathStr = sysPath.string();
    SC_HANDLE svc = CreateServiceA(scm, SERVICE_NAME, SERVICE_NAME,
                                   SERVICE_ALL_ACCESS, SERVICE_KERNEL_DRIVER,
                                   SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL,
                                   pathStr.c_str(),
                                   nullptr, nullptr, nullptr, nullptr, nullptr);
    if (!svc) {
        CloseServiceHandle(scm);
        return false;
    }

    if (!StartServiceA(svc, 0, nullptr)) {
        DWORD e = GetLastError();
        if (e != ERROR_SERVICE_ALREADY_RUNNING) {
            DeleteService(svc);
            CloseServiceHandle(svc);
            CloseServiceHandle(scm);
            return false;
        }
    }

    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return true;
}

void WinIo64Driver::stopService() {
    SC_HANDLE scm = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!scm) return;

    SC_HANDLE svc = OpenServiceA(scm, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (svc) {
        SERVICE_STATUS ss{};
        ControlService(svc, SERVICE_CONTROL_STOP, &ss);
        Sleep(300);
        DeleteService(svc);
        CloseServiceHandle(svc);
    }
    CloseServiceHandle(scm);
}

} // namespace j4va
