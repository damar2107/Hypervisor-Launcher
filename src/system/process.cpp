#include "process.hpp"
#include "../core/platform.hpp"
#include <cstdio>

namespace fs = std::filesystem;

namespace j4va {

Result<DWORD> ProcessLauncher::launch(const fs::path& exe,
                                       const fs::path& workingDir) {
    std::wstring cmd = L"\"" + exe.wstring() + L"\"";

    STARTUPINFOW si{};
    PROCESS_INFORMATION pi{};
    si.cb = sizeof(si);

    if (!CreateProcessW(exe.wstring().c_str(), cmd.data(),
                        nullptr, nullptr, FALSE, 0, nullptr,
                        workingDir.wstring().c_str(),
                        &si, &pi)) {
        return Result<DWORD>::err(Error::lastWin32("CreateProcess failed"));
    }

    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    return Result<DWORD>::ok(exitCode);
}

std::string ProcessLauncher::captureOutput(const std::string& cmd) {
    std::string result;
    FILE* pipe = _popen(cmd.c_str(), "r");
    if (!pipe) return result;

    char buf[256];
    while (fgets(buf, sizeof(buf), pipe))
        result += buf;
    _pclose(pipe);
    return result;
}

} // namespace j4va
