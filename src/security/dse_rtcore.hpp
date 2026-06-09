#pragma once
#include "dse_bypass.hpp"
#include "rtcore64.hpp"
#include "../core/logging.hpp"

namespace j4va {

class DseRtCore64 : public IDseBypass {
public:
    explicit DseRtCore64(ILogger& logger);

    Result<DseInfo> disable(const std::filesystem::path& driverPath) override;
    Result<void> restore(const DseInfo& info) override;
    void cleanup() override;
    std::string name() const override { return "RTCore64 BYOVD"; }
    std::string description() const override { return "Universal, recommended"; }

private:
    ILogger& logger_;
    RtCore64Driver driver_;
    
    bool findCiOptionsAddress(uint64_t kernelImageBase, uint64_t* outAddr, DWORD buildNumber);
    static bool getKernelImageBase(const char* moduleName, uint64_t* base, ULONG* size);
    static bool getOsVersion(OSVERSIONINFOW* osvi);
};

} // namespace j4va
