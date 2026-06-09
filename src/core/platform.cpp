#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <intrin.h>
#include <winternl.h>
#include <cstring>
#include <sstream>
#include <algorithm>

#include "platform.hpp"

namespace j4va {

CpuVendor detectCpuVendor(std::string& vendorOut) {
    int r[4]{};
    __cpuid(r, 0);
    char v[13]{};
    std::memcpy(v + 0, &r[1], 4);
    std::memcpy(v + 4, &r[3], 4);
    std::memcpy(v + 8, &r[2], 4);
    v[12] = '\0';
    vendorOut = v;
    if (vendorOut == "AuthenticAMD") return CpuVendor::AMD;
    if (vendorOut == "GenuineIntel") return CpuVendor::Intel;
    return CpuVendor::Unknown;
}

bool isRunningAsAdmin() {
    BOOL  yes = FALSE;
    PSID  grp = nullptr;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&ntAuth, 2,
            SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
            0, 0, 0, 0, 0, 0, &grp)) {
        CheckTokenMembership(nullptr, grp, &yes);
        FreeSid(grp);
    }
    return yes == TRUE;
}

bool selfElevate() {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask  = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = exePath;
    sei.nShow  = SW_NORMAL;

    return ShellExecuteExW(&sei) != FALSE;
}

static DWORD getBuildNumber() {
    using PFN_RtlGetVersion = NTSTATUS (NTAPI*)(PRTL_OSVERSIONINFOW);
    HMODULE h = GetModuleHandleW(L"ntdll.dll");
    if (!h) return 0;
    auto fn = reinterpret_cast<PFN_RtlGetVersion>(GetProcAddress(h, "RtlGetVersion"));
    if (!fn) return 0;
    OSVERSIONINFOW osvi{};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    if (fn(&osvi) != 0) return 0;
    return osvi.dwBuildNumber;
}

PlatformInfo detectPlatform() {
    PlatformInfo info;
    info.cpu = detectCpuVendor(info.cpuVendorString);
    info.isAdmin = isRunningAsAdmin();
    info.buildNumber = getBuildNumber();

    std::ostringstream oss;
    if (info.buildNumber >= 22000) {
        oss << "Windows 11 (Build " << info.buildNumber << ")";
    } else if (info.buildNumber >= 10240) {
        oss << "Windows 10 (Build " << info.buildNumber << ")";
    } else {
        oss << "Windows (Build " << info.buildNumber << ")";
    }
    info.osName = oss.str();

    return info;
}

std::string formatWin32Error(DWORD code) {
    char buf[512]{};
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, code, 0, buf, sizeof(buf), nullptr);
    for (int i = static_cast<int>(strlen(buf)) - 1; i >= 0 && (buf[i] == '\n' || buf[i] == '\r'); --i)
        buf[i] = '\0';
    std::ostringstream s;
    s << buf << " (0x" << std::hex << code << ")";
    return s.str();
}

} // namespace j4va
