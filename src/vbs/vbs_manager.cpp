#include "vbs_manager.hpp"
#include "../system/process.hpp"
#include <algorithm>
#include <iostream>
#include <sstream> 

namespace j4va {

VbsManager::VbsManager(ILogger& logger) : logger_(logger) {}

std::string VbsManager::getHypervisorLaunchType() {
    std::string out = ProcessLauncher::captureOutput("bcdedit /enum {current} 2>nul");
    std::istringstream iss(out);
    std::string line;
    while (std::getline(iss, line)) {
        if (line.find("hypervisorlaunchtype") != std::string::npos) {
            auto pos = line.find_last_of(" \t");
            if (pos != std::string::npos) {
                std::string val = line.substr(pos + 1);
                // Trim trailing \r\n
                while (!val.empty() && (val.back() == '\r' || val.back() == '\n'))
                    val.pop_back();
                return val;
            }
        }
    }
    return "";
}

VbsState VbsManager::checkState() const {
    VbsState s;

    DWORD vbs = Registry::getDwordOr(HKEY_LOCAL_MACHINE,
        "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard",
        "EnableVirtualizationBasedSecurity", 0);
    s.vbsEnabled = (vbs == 1);

    DWORD hvci = Registry::getDwordOr(HKEY_LOCAL_MACHINE,
        "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",
        "Enabled", 0);
    s.hvciEnabled = (hvci == 1);

    s.hypervisorType = getHypervisorLaunchType();
    if (s.hypervisorType.empty()) {
        s.hypervisorOn = s.vbsEnabled;
    } else {
        std::string lower = s.hypervisorType;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        s.hypervisorOn = (lower != "off");
    }

    return s;
}

bool VbsManager::disable(const VbsState& current) {
    bool anyChange = false;
    bool needReboot = false;

    if (current.vbsEnabled) {
        Registry::setDword(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigVBS", 1);
        Registry::setDword(HKEY_LOCAL_MACHINE,
            "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard",
            "EnableVirtualizationBasedSecurity", 0);
        logger_.ok("VBS (Virtualization-based Security) disabled via registry.");
        anyChange = true;
        needReboot = true;
    }

    if (current.hvciEnabled) {
        Registry::setDword(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigHVCI", 1);
        Registry::setDword(HKEY_LOCAL_MACHINE,
            "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",
            "Enabled", 0);
        logger_.ok("HVCI (Memory Integrity) disabled via registry.");
        anyChange = true;
        needReboot = true;
    }

    if (current.hypervisorOn) {
        Registry::setDword(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigHypervisor", 1);
        int ret = system("bcdedit /set hypervisorlaunchtype off >nul 2>&1");
        if (ret == 0) {
            logger_.ok("Windows Hypervisor disabled (bcdedit hypervisorlaunchtype off).");
            anyChange = true;
            needReboot = true;
        } else {
            logger_.error("Failed to disable Windows Hypervisor via bcdedit.");
        }
    }

    if (needReboot) {
        logger_.warn("=== REBOOT REQUIRED ===");
        logger_.warn("VBS/Hypervisor changes require a system restart to take effect.");
        logger_.warn("Please reboot your PC, then run this launcher again.");

        std::cout << "\n  [1] Restart Now\n  [2] Restart Later\n\n  Select: ";
        std::string ch;
        std::getline(std::cin, ch);
        if (ch == "1") {
            system("shutdown /r /t 3");
        }
    }

    return anyChange;
}

bool VbsManager::revert() {
    bool anyReverted = false;
    DWORD origVBS = Registry::getDwordOr(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigVBS", 0);
    DWORD curVBS  = Registry::getDwordOr(HKEY_LOCAL_MACHINE,
        "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard",
        "EnableVirtualizationBasedSecurity", 0);
    if (origVBS == 1 || curVBS == 0) {
        Registry::setDword(HKEY_LOCAL_MACHINE,
            "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard",
            "EnableVirtualizationBasedSecurity", 1);
        Registry::deleteValue(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigVBS");
        logger_.ok("VBS (Virtualization-based Security) re-enabled.");
        anyReverted = true;
    }

    DWORD origHVCI = Registry::getDwordOr(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigHVCI", 0);
    DWORD curHVCI  = Registry::getDwordOr(HKEY_LOCAL_MACHINE,
        "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",
        "Enabled", 0);
    if (origHVCI == 1 || curHVCI == 0) {
        Registry::setDword(HKEY_LOCAL_MACHINE,
            "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",
            "Enabled", 1);
        Registry::deleteValue(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigHVCI");
        logger_.ok("HVCI (Memory Integrity) re-enabled.");
        anyReverted = true;
    }

    DWORD origHyp = Registry::getDwordOr(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigHypervisor", 0);
    std::string hypType = getHypervisorLaunchType();
    std::string hypLower = hypType;
    std::transform(hypLower.begin(), hypLower.end(), hypLower.begin(), ::tolower);
    if (origHyp == 1 || hypLower == "off" || hypType.empty()) {
        int ret = system("bcdedit /set hypervisorlaunchtype auto >nul 2>&1");
        if (ret == 0) {
            Registry::deleteValue(HKEY_LOCAL_MACHINE, J4VA_REG_KEY, "OrigHypervisor");
            logger_.ok("Windows Hypervisor re-enabled (bcdedit hypervisorlaunchtype auto).");
            anyReverted = true;
        } else {
            logger_.error("Failed to re-enable hypervisor via bcdedit.");
        }
    }

    if (!anyReverted) {
        logger_.info("All settings already at default. No changes needed.");
    } else {
        logger_.warn("=== REBOOT REQUIRED ===");
        logger_.warn("Changes require a system restart to take effect.");

        std::cout << "\n  [1] Restart Now\n  [2] Restart Later\n\n  Select: ";
        std::string ch;
        std::getline(std::cin, ch);
        if (ch == "1") {
            system("shutdown /r /t 3");
        }
    }
    return anyReverted;
}

bool VbsManager::isBlocking(const VbsState& state) {
    return state.vbsEnabled || state.hvciEnabled || state.hypervisorOn;
}

} // namespace j4va
