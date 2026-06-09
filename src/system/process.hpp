#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <filesystem>

#include "../core/result.hpp"

namespace j4va {

class ProcessLauncher {
public:
    static Result<DWORD> launch(const std::filesystem::path& exe,
                                const std::filesystem::path& workingDir);

    static std::string captureOutput(const std::string& cmd);
};

} // namespace j4va
