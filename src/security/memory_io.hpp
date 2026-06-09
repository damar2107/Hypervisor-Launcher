#pragma once
#include "../core/result.hpp"

namespace j4va {

class IMemoryIO {
public:
    virtual ~IMemoryIO() = default;

    virtual Result<DWORD> read(DWORD64 address, DWORD size) = 0;

    virtual Result<void> write(DWORD64 address, DWORD size, DWORD value) = 0;
};

} // namespace j4va
