#pragma once
#include <string>
#include <filesystem>
#include <cstdint>

#include "../core/result.hpp"

namespace j4va {

struct DseInfo {
    uint64_t imageBase = 0;
    uint64_t imageSize = 0;
    uint64_t patchAddress = 0;
    uint32_t originalValue = 0;
    uint32_t patchedValue = 0;
    uint32_t patchSize = 4;
    std::string moduleName;
    std::string variableName;
    std::string osName;
    uint32_t buildNumber = 0;
};

class IDseBypass {
public:
    virtual ~IDseBypass() = default;
    virtual Result<DseInfo> disable(const std::filesystem::path& driverPath) = 0;
    virtual Result<void> restore(const DseInfo& info) = 0;
    virtual void cleanup() = 0;
    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
};

} // namespace j4va
