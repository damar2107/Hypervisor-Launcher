#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <cstdint>

#include "../core/result.hpp"
#include "../core/handles.hpp"

namespace j4va {

class WinIo64Driver {
public:
    ~WinIo64Driver();

    Result<void> load(const std::filesystem::path& sysPath);

    Result<uint64_t> mapPhysical(uint64_t physAddr, uint64_t size);

    bool unmapPhysical(uint64_t physAddr, uint64_t size, uint64_t physHandle,
                       uint64_t physLinear, uint64_t physSection);

    Result<bool> readPhysical(uint64_t addr, void* buf, uint64_t size);

    Result<bool> writePhysical(uint64_t addr, const void* buf, uint64_t size);

    Result<uint64_t> findPattern(uint64_t start, uint64_t range,
                                  const unsigned char* pattern, size_t patternSize);

    void unload();

    bool isLoaded() const;

private:
    FileHandle device_;
    bool serviceCreated_ = false;

    static constexpr DWORD IOCTL_MAP   = 0x80102040;
    static constexpr DWORD IOCTL_UNMAP = 0x80102044;
    static constexpr const char* SERVICE_NAME = "winio_javaloader";
    static constexpr const char* DEVICE_LINK  = "\\\\.\\WinIo";

    struct WinioPacket {
        uint64_t size;
        uint64_t phys_address;
        uint64_t phys_handle;
        uint64_t phys_linear;
        uint64_t phys_section;
    };

    bool startService(const std::filesystem::path& sysPath);
    void stopService();
};

} // namespace j4va
