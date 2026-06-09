#include "service_manager.hpp"
#include "../core/platform.hpp"

namespace fs = std::filesystem;

namespace j4va {

ServiceManager::ServiceManager()
    : scm_(OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ALL_ACCESS))
{}

Result<void> ServiceManager::install(const fs::path& driverPath,
                                      const std::wstring& svcName) {
    if (!scm_)
        return Result<void>::err(Error::lastWin32("OpenSCManager failed"));
    cleanup(svcName);
    std::wstring pathW = driverPath.wstring();
    SC_HANDLE svc = CreateServiceW(
        scm_.get(), svcName.c_str(), svcName.c_str(),
        SERVICE_ALL_ACCESS, SERVICE_KERNEL_DRIVER,
        SERVICE_DEMAND_START, SERVICE_ERROR_IGNORE,
        pathW.c_str(),
        nullptr, nullptr, nullptr, nullptr, nullptr);

    if (!svc)
        return Result<void>::err(Error::lastWin32("CreateService failed"));

    ServiceHandle svcHandle(svc);

    if (!StartServiceW(svc, 0, nullptr)) {
        DWORD err = GetLastError();
        if (err != ERROR_SERVICE_ALREADY_RUNNING) {
            DeleteService(svc);
            return Result<void>::err(err, "StartService failed: " + formatWin32Error(err));
        }
    }
    SERVICE_STATUS_PROCESS ssp{};
    DWORD needed = 0;
    if (QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO,
            reinterpret_cast<LPBYTE>(&ssp), sizeof(ssp), &needed) &&
        ssp.dwCurrentState == SERVICE_RUNNING) {
    }

    return Result<void>::ok();
}

Result<void> ServiceManager::unload(const std::wstring& svcName) {
    if (!scm_)
        return Result<void>::err(Error::lastWin32("OpenSCManager failed"));

    SC_HANDLE svc = OpenServiceW(scm_.get(), svcName.c_str(), SERVICE_ALL_ACCESS);
    if (!svc) {
        DWORD err = GetLastError();
        if (err == ERROR_SERVICE_DOES_NOT_EXIST)
            return Result<void>::ok();
        return Result<void>::err(err, "OpenService failed");
    }
    ServiceHandle svcHandle(svc);

    stopService(svc, svcName);
    deleteService(svc);

    return Result<void>::ok();
}

Result<void> ServiceManager::cleanup(const std::wstring& svcName) {
    if (!scm_)
        return Result<void>::err(Error::lastWin32("OpenSCManager failed"));

    SC_HANDLE svc = OpenServiceW(scm_.get(), svcName.c_str(), SERVICE_ALL_ACCESS);
    if (!svc) return Result<void>::ok();

    ServiceHandle svcHandle(svc);

    SERVICE_STATUS ss{};
    if (ControlService(svc, SERVICE_CONTROL_STOP, &ss)) {
        Sleep(1200);
    }

    DeleteService(svc);
    return Result<void>::ok();
}

bool ServiceManager::isRunning(const std::wstring& svcName) {
    if (!scm_) return false;

    SC_HANDLE svc = OpenServiceW(scm_.get(), svcName.c_str(), SERVICE_QUERY_STATUS);
    if (!svc) return false;

    SERVICE_STATUS_PROCESS ssp{};
    DWORD needed = 0;
    bool running = false;

    if (QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO,
            reinterpret_cast<LPBYTE>(&ssp), sizeof(ssp), &needed)) {
        running = (ssp.dwCurrentState == SERVICE_RUNNING);
    }

    CloseServiceHandle(svc);
    return running;
}

bool ServiceManager::stopService(SC_HANDLE svc, const std::wstring& /*svcName*/) {
    const int maxRetries = 3;
    SERVICE_STATUS ss{};

    for (int retry = 0; retry < maxRetries; ++retry) {
        if (retry > 0) Sleep(500);

        if (!ControlService(svc, SERVICE_CONTROL_STOP, &ss)) {
            DWORD err = GetLastError();
            if (err == ERROR_SERVICE_NOT_ACTIVE) return true;
            continue;
        }
        for (int i = 0; i < 50; ++i) {
            Sleep(100);
            if (QueryServiceStatus(svc, &ss) && ss.dwCurrentState == SERVICE_STOPPED)
                return true;
        }
    }
    return false;
}

bool ServiceManager::deleteService(SC_HANDLE svc) {
    const int maxRetries = 3;

    for (int retry = 0; retry < maxRetries; ++retry) {
        if (retry > 0) Sleep(300);

        if (DeleteService(svc)) return true;

        DWORD err = GetLastError();
        if (err == ERROR_SERVICE_MARKED_FOR_DELETE) return true;
    }
    return false;
}

} // namespace j4va
