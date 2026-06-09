#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include "../core/result.hpp"

namespace j4va {

class Registry {
public:
    static Result<DWORD> getDword(HKEY root, const char* subKey,
                                   const char* valueName, DWORD def = 0);
    static Result<void> setDword(HKEY root, const char* subKey,
                                  const char* valueName, DWORD val);
    static Result<void> deleteValue(HKEY root, const char* subKey,
                                     const char* valueName);
    static DWORD getDwordOr(HKEY root, const char* subKey,
                             const char* valueName, DWORD def);
};

} // namespace j4va
