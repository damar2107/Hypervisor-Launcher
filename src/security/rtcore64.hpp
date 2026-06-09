#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <cstdint>

#include "../core/result.hpp"
#include "../core/handles.hpp"
#include "memory_io.hpp"

namespace j4va {

class RtCore64Driver : public IMemoryIO {
public:
    ~RtCore64Driver() override;

    Result<void> load(const std::filesystem::path& sysPath);

    Result<DWORD> read(DWORD64 address, DWORD size) override;

    Result<void> write(DWORD64 address, DWORD size, DWORD value) override;

    void unload();

    bool isLoaded() const;

private:
    FileHandle device_;
    bool serviceCreated_ = false;

    static constexpr const char* SERVICE_NAME = "RTCore64";
    static constexpr const char* DEVICE_LINK  = "\\\\.\\RTCore64";
    static constexpr DWORD IOCTL_READ  = 0x80002048;
    static constexpr DWORD IOCTL_WRITE = 0x8000204C;

#pragma pack(push, 1)
    struct ReadWriteRequest {
        BYTE    Unknown0[8];
        DWORD64 Address;
        BYTE    Unknown1[8];
        DWORD   Size;
        DWORD   Value;
        BYTE    Unknown2[16];
    };
#pragma pack(pop)

    bool startService(const std::filesystem::path& sysPath);
    void stopAndDeleteService();
};

} // namespace j4va
