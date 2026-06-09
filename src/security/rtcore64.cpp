#include "rtcore64.hpp"
#include <winsvc.h>

namespace fs = std::filesystem;

namespace j4va {

RtCore64Driver::~RtCore64Driver() {
    unload();
}

Result<void> RtCore64Driver::load(const fs::path& sysPath) {
    if (!fs::exists(sysPath))
        return Result<void>::err(ERROR_FILE_NOT_FOUND,
            "RTCore64.sys not found: " + sysPath.string());

    stopAndDeleteService();
    Sleep(200);

    if (!startService(sysPath))
        return Result<void>::err(Error::lastWin32("Failed to start RTCore64 service"));
    serviceCreated_ = true;

    HANDLE h = CreateFileA(DEVICE_LINK,
                           GENERIC_READ | GENERIC_WRITE, 0,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        stopAndDeleteService();
        serviceCreated_ = false;
        return Result<void>::err(Error::lastWin32("CreateFile(RTCore64) failed"));
    }
    device_.reset(h);

    return Result<void>::ok();
}

Result<DWORD> RtCore64Driver::read(DWORD64 address, DWORD size) {
    if (!device_)
        return Result<DWORD>::err(ERROR_INVALID_HANDLE, "RTCore64 device not open");

    ReadWriteRequest req{};
    req.Address = address;
    req.Size = size;
    DWORD bytes;

    if (!DeviceIoControl(device_.get(), IOCTL_READ,
                         &req, sizeof(req), &req, sizeof(req), &bytes, nullptr))
        return Result<DWORD>::err(Error::lastWin32("RTCore64 read IOCTL failed"));

    return Result<DWORD>::ok(req.Value);
}

Result<void> RtCore64Driver::write(DWORD64 address, DWORD size, DWORD value) {
    if (!device_)
        return Result<void>::err(ERROR_INVALID_HANDLE, "RTCore64 device not open");

    ReadWriteRequest req{};
    req.Address = address;
    req.Size = size;
    req.Value = value;
    DWORD bytes;

    if (!DeviceIoControl(device_.get(), IOCTL_WRITE,
                         &req, sizeof(req), &req, sizeof(req), &bytes, nullptr))
        return Result<void>::err(Error::lastWin32("RTCore64 write IOCTL failed"));

    return Result<void>::ok();
}

void RtCore64Driver::unload() {
    if (device_) {
        device_.reset();
    }
    if (serviceCreated_) {
        stopAndDeleteService();
        serviceCreated_ = false;
    }
}

bool RtCore64Driver::isLoaded() const {
    return static_cast<bool>(device_);
}

bool RtCore64Driver::startService(const fs::path& sysPath) {
    SC_HANDLE scm = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!scm) return false;

    SC_HANDLE svc = OpenServiceA(scm, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (!svc) {
        std::string pathStr = sysPath.string();
        svc = CreateServiceA(scm, SERVICE_NAME, SERVICE_NAME,
                             SERVICE_ALL_ACCESS, SERVICE_KERNEL_DRIVER,
                             SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL,
                             pathStr.c_str(),
                             nullptr, nullptr, nullptr, nullptr, nullptr);
        if (!svc) {
            CloseServiceHandle(scm);
            return false;
        }
    }

    SERVICE_STATUS_PROCESS ssp{};
    DWORD needed = 0;
    bool running = false;
    if (QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO,
                             reinterpret_cast<LPBYTE>(&ssp), sizeof(ssp), &needed)) {
        running = (ssp.dwCurrentState == SERVICE_RUNNING);
    }

    if (!running) {
        if (!StartServiceA(svc, 0, nullptr)) {
            DWORD e = GetLastError();
            if (e != ERROR_SERVICE_ALREADY_RUNNING) {
                CloseServiceHandle(svc);
                CloseServiceHandle(scm);
                return false;
            }
        }
    }

    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return true;
}

void RtCore64Driver::stopAndDeleteService() {
    SC_HANDLE scm = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!scm) return;

    SC_HANDLE svc = OpenServiceA(scm, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (svc) {
        SERVICE_STATUS_PROCESS ssp{};
        DWORD needed = 0;
        if (QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO,
                                 reinterpret_cast<LPBYTE>(&ssp), sizeof(ssp), &needed) &&
            ssp.dwCurrentState != SERVICE_STOPPED &&
            (ssp.dwControlsAccepted & SERVICE_ACCEPT_STOP)) {
            SERVICE_STATUS ss{};
            ControlService(svc, SERVICE_CONTROL_STOP, &ss);
            for (int i = 0; i < 10; ++i) {
                Sleep(200);
                QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO,
                                     reinterpret_cast<LPBYTE>(&ssp), sizeof(ssp), &needed);
                if (ssp.dwCurrentState == SERVICE_STOPPED) break;
            }
        }
        DeleteService(svc);
        CloseServiceHandle(svc);

        char subKey[MAX_PATH];
        lstrcpyA(subKey, "SYSTEM\\CurrentControlSet\\services\\");
        lstrcatA(subKey, SERVICE_NAME);
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, subKey, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS) {
            DWORD flag = 1;
            RegSetValueExA(hKey, "DeleteFlag", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&flag), sizeof(DWORD));
            RegCloseKey(hKey);
        }
    }
    CloseServiceHandle(scm);
}

} // namespace j4va
