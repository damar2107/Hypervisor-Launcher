#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsvc.h>
#include <string>
#include <filesystem>

#include "../core/result.hpp"
#include "../core/handles.hpp"

namespace j4va {

class ServiceManager {
public:
    ServiceManager();

    Result<void> install(const std::filesystem::path& driverPath,
                         const std::wstring& svcName);
    Result<void> unload(const std::wstring& svcName);
    Result<void> cleanup(const std::wstring& svcName);
    bool isRunning(const std::wstring& svcName);

private:
    ServiceHandle scm_;
    bool stopService(SC_HANDLE svc, const std::wstring& svcName);
    bool deleteService(SC_HANDLE svc);
};

} // namespace j4va
