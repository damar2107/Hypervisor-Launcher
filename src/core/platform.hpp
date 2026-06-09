#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <cstdint>

namespace j4va {

enum class CpuVendor { AMD, Intel, Unknown };

struct PlatformInfo {
    CpuVendor cpu = CpuVendor::Unknown;
    std::string cpuVendorString;
    DWORD buildNumber = 0;
    std::string osName;
    bool isAdmin = false;
};

CpuVendor detectCpuVendor(std::string& vendorOut);
bool isRunningAsAdmin();
bool selfElevate();
PlatformInfo detectPlatform();
std::string formatWin32Error(DWORD code);

} // namespace j4va
