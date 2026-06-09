#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <string>

#include "../core/result.hpp"
#include "../core/logging.hpp"
#include "../system/registry.hpp"

namespace j4va {

constexpr const char* J4VA_REG_KEY = "SOFTWARE\\J4valoader";

struct VbsState {
    bool vbsEnabled = false;
    bool hvciEnabled = false;
    bool hypervisorOn = false;
    std::string hypervisorType;
};

class VbsManager {
public:
    explicit VbsManager(ILogger& logger);
    VbsState checkState() const;
    bool disable(const VbsState& current);
    bool revert();
    static bool isBlocking(const VbsState& state);
private:
    ILogger& logger_;
    static std::string getHypervisorLaunchType();
};

} // namespace j4va
