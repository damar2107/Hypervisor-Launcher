#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>

#include <iostream>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <filesystem>

#include "core/result.hpp"
#include "core/handles.hpp"
#include "core/logging.hpp"
#include "core/platform.hpp"
#include "core/config.hpp"
#include "system/registry.hpp"
#include "system/service_manager.hpp"
#include "system/process.hpp"
#include "security/dse_bypass.hpp"
#include "security/dse_rtcore.hpp"
#include "security/dse_hook.hpp"
#include "vbs/vbs_manager.hpp"

namespace fs = std::filesystem;
using namespace j4va;

static fs::path exeDir() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return fs::path(buf).parent_path();
}

static void banner() {
    std::cout
        << "\n"
        << "  +============================================================+\n"
        << "  |                                                            |\n"
        << "  |              J4valoader Hypervisor Launcher                |\n"
        << "  |                                                            |\n"
        << "  +============================================================+\n"
        << "\n";
}

static void pause() {
    std::cout << "\nPress Enter to exit...";
    std::cin.get();
}

static std::wstring openFileDialog() {
    wchar_t filename[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = nullptr;
    ofn.lpstrFilter = L"Executable Files (*.exe)\0*.exe\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile   = filename;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrTitle  = L"Select Game Executable";
    ofn.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) return std::wstring(filename);
    return L"";
}

static std::wstring openDriverDialog() {
    wchar_t filename[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = nullptr;
    ofn.lpstrFilter = L"Driver Files (*.sys)\0*.sys\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile   = filename;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrTitle  = L"Select Kernel Driver (.sys)";
    ofn.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) return std::wstring(filename);
    return L"";
}

static void updateIniGamePath(const fs::path& iniPath, const std::wstring& gamePath) {
    std::string gamePathStr(gamePath.begin(), gamePath.end());
    std::ifstream inFile(iniPath);
    std::stringstream buffer;
    buffer << inFile.rdbuf();
    inFile.close();
    std::string content = buffer.str();
    size_t pos = content.find("exe =");
    if (pos == std::string::npos) pos = content.find("exe=");
    if (pos != std::string::npos) {
        size_t lineEnd = content.find('\n', pos);
        if (lineEnd == std::string::npos) lineEnd = content.length();
        content.replace(pos, lineEnd - pos, "exe = " + gamePathStr);
    }
    std::ofstream outFile(iniPath);
    outFile << content;
}

int main() {
    SetConsoleTitleA("J4valoader Hypervisor Launcher");
    banner();

    ConsoleLogger logger;
    const fs::path base    = exeDir();
    const fs::path iniPath = base / "javaloader.ini";

    PlatformInfo platform = detectPlatform();
    if (!platform.isAdmin) {
        logger.warn("Administrator privileges required. Requesting elevation...");
        if (!selfElevate())
            logger.error("Failed to elevate. Please right-click and 'Run as administrator'.");
        return 0;
    }
    logger.ok("Administrator privileges confirmed.");
    logger.info(platform.osName);

    VbsManager vbs(logger);
    VbsState vbsState = vbs.checkState();

    if (!VbsManager::isBlocking(vbsState)) {
        logger.ok("System requirements met:");
        logger.ok("  VBS              : OFF");
        logger.ok("  HVCI             : OFF");
        logger.ok("  Windows Hypervisor: OFF");

        std::cout << "\n  +---------------------------------------------------------+\n"
                  << "  |               System Ready for Hypervisor               |\n"
                  << "  +---------------------------------------------------------+\n\n"
                  << "    [1] Continue     - Launch hypervisor session\n"
                  << "    [2] Revert       - Restore VBS/Hypervisor to original state\n"
                  << "    [3] Exit\n\n"
                  << "  Select [1-3]: ";

        std::string choice;
        std::getline(std::cin, choice);
        if (choice == "3") return 0;
        if (choice == "2") { vbs.revert(); pause(); return 0; }
    } else {
        logger.warn("VBS/Hypervisor blocking detected:");
        if (vbsState.vbsEnabled)  logger.warn("  VBS              : ENABLED");
        else                      logger.ok("  VBS              : OFF");
        if (vbsState.hvciEnabled) logger.warn("  HVCI             : ENABLED");
        else                      logger.ok("  HVCI             : OFF");
        if (vbsState.hypervisorOn) logger.warn("  Windows Hypervisor: ON (" + vbsState.hypervisorType + ")");
        else                       logger.ok("  Windows Hypervisor: OFF");

        logger.error("Custom hypervisor cannot load while Windows Hypervisor owns VT-x/SVM.");

        std::cout << "\n  +---------------------------------------------------------+\n"
                  << "  |            Action Required: Disable VBS/Hypervisor       |\n"
                  << "  +---------------------------------------------------------+\n\n"
                  << "    [1] Disable now  - Turn off VBS/Hypervisor (requires reboot)\n"
                  << "    [2] Continue     - Proceed anyway (driver-only, no hypervisor)\n"
                  << "    [3] Revert       - Restore VBS/Hypervisor to original state\n"
                  << "    [4] Exit\n\n"
                  << "  Select [1-4]: ";

        std::string choice;
        std::getline(std::cin, choice);
        if (choice == "4") return 0;
        if (choice == "3") { vbs.revert(); pause(); return 0; }
        if (choice == "1") { vbs.disable(vbsState); pause(); return 0; }
        if (choice != "2" && !choice.empty()) {
            logger.error("Invalid option."); pause(); return 1;
        }
        logger.warn("Continuing without disabling VBS/Hypervisor (driver-only mode)...");
    }

    if (!fs::exists(iniPath)) {
        writeDefaultConfig(iniPath);
        logger.warn("javaloader.ini not found - created a default one.");
        logger.warn("Please edit it and set [Game] exe= to your game path, then re-run.");
        pause(); return 1;
    }

    AppConfig config = loadConfig(iniPath);
    logger.ok("Loaded config: " + iniPath.string());

    if (config.gamePath.empty() || config.gamePath.filename() == "game.exe") {
        logger.warn("Game executable not configured.");
        logger.info("Please select your game executable...");
        std::wstring selected = openFileDialog();
        if (selected.empty()) { logger.error("No file selected."); pause(); return 1; }
        updateIniGamePath(iniPath, selected);
        logger.ok("Configuration saved to javaloader.ini");
        config.gamePath = fs::path(selected);
    }

    if (!fs::exists(config.gamePath)) {
        logger.error("Game executable not found: " + config.gamePath.string());
        pause(); return 1;
    }

    if (!config.cpuOverride.empty() && config.cpuOverride != "auto") {
        if (config.cpuOverride == "amd") {
            platform.cpu = CpuVendor::AMD;
            platform.cpuVendorString = "AMD (Manual Override)";
            logger.warn("CPU detection overridden to AMD via config");
        } else if (config.cpuOverride == "intel") {
            platform.cpu = CpuVendor::Intel;
            platform.cpuVendorString = "Intel (Manual Override)";
            logger.warn("CPU detection overridden to Intel via config");
        }
    }

    fs::path driverPath = resolveDriverPath(config, platform.cpu, base);
    if (driverPath.empty()) {
        logger.error("Unknown CPU vendor: " + platform.cpuVendorString);
        pause(); return 1;
    }

    std::string cpuLabel = (platform.cpu == CpuVendor::AMD ? "AMD" : "Intel")
                           + std::string(" (") + platform.cpuVendorString + ")";
    logger.info("CPU       : " + cpuLabel);
    logger.info("Driver    : " + driverPath.filename().string());
    logger.info("Service   : " + std::string(config.serviceName.begin(), config.serviceName.end()));

    std::cout << "\n  +---------------------------------------------------------+\n"
              << "  |                   DSE Bypass Method                     |\n"
              << "  +---------------------------------------------------------+\n\n"
              << "    [1] RTCore64     - BYOVD DSE bypass (Universal, recommended)\n"
              << "    [2] DSE Hook     - Physical memory patch (WinIO64, fast)\n"
              << "    [3] Skip         - Manual Test Mode (bcdedit)\n\n"
              << "  Select [1-3]: ";

    std::string dseChoice;
    std::getline(std::cin, dseChoice);

    if (dseChoice != "1" && dseChoice != "2" && dseChoice != "3" && !dseChoice.empty()) {
        logger.error("Invalid option."); pause(); return 1;
    }

    bool useRtCore  = (dseChoice == "1" || dseChoice.empty());
    bool useDseHook = (dseChoice == "2");

    std::unique_ptr<IDseBypass> bypass;
    if (useRtCore)  bypass = std::make_unique<DseRtCore64>(logger);
    if (useDseHook) bypass = std::make_unique<DseHook>(logger);

    DseInfo dseInfo{};
    bool dseActive = false;

    if (bypass) {
        fs::path bypassDriver = base / "javaloader" / "vulndriver";
        bypassDriver /= useRtCore ? "RTCore64.sys" : "WinIO64.sys";

        std::cout << "\n  > Initializing " << bypass->name() << "...\n";

        if (!fs::exists(bypassDriver)) {
            logger.error(bypassDriver.filename().string() + " not found at: " + bypassDriver.string());
            logger.warn("Place the vulnerable driver in javaloader\\vulndriver\\ folder.");
            pause(); return 1;
        }

        auto result = bypass->disable(bypassDriver);
        if (result.isErr()) {
            logger.error("DSE bypass failed: " + result.error().message);
            bypass->cleanup();
            pause(); return 1;
        }
        dseInfo = result.value();
        dseActive = true;

        if (useRtCore) {
            std::cout << "  > Stabilizing kernel state...\n";
            Sleep(1500);
        }
    } else {
        std::cout << "\n  > Skipping DSE bypass (Test Mode assumed)\n";
        logger.warn("If driver load fails, enable Test Mode:");
        logger.warn("  bcdedit /set testsigning on");
        logger.warn("  bcdedit /set nointegritychecks on");
        Sleep(2000);
    }

    std::cout << "\n  +---------------------------------------------------------+\n"
              << "  |                   Driver Load Mode                       |\n"
              << "  +---------------------------------------------------------+\n\n"
              << "    [1] Hypervisor   - Load configured driver ("
              << driverPath.filename().string() << ")\n"
              << "    [2] Custom       - Browse for a .sys driver file\n\n"
              << "  Select [1-2]: ";

    std::string drvChoice;
    std::getline(std::cin, drvChoice);

    if (drvChoice == "2") {
        std::wstring customPath = openDriverDialog();
        if (customPath.empty()) {
            logger.error("No driver file selected.");
            if (dseActive) { bypass->restore(dseInfo); bypass->cleanup(); }
            pause(); return 1;
        }
        driverPath = fs::path(customPath);
        std::string customSvcName = driverPath.stem().string();
        config.serviceName = std::wstring(customSvcName.begin(), customSvcName.end());
        logger.ok("Custom driver: " + driverPath.string());
    }

    if (!fs::exists(driverPath)) {
        logger.error("Driver file not found: " + driverPath.string());
        if (dseActive) { bypass->restore(dseInfo); bypass->cleanup(); }
        pause(); return 1;
    }

    ServiceManager svcMgr;

    if (useDseHook && bypass) {
        auto* hook = static_cast<DseHook*>(bypass.get());
        fs::path winioPath = base / "javaloader" / "vulndriver" / "WinIO64.sys";
        std::cout << "\n  > DSE Hook: patching kernel & loading driver atomically...\n";
        auto loadResult = hook->loadDriverAtomic(driverPath, config.serviceName);
        if (loadResult.isErr() || !loadResult.value()) {
            logger.error("DSE Hook failed to load driver.");
            bypass->restore(dseInfo);
            bypass->cleanup();
            pause(); return 1;
        }
    } else {
        std::cout << "\n  > Installing kernel driver: " << driverPath.filename().string() << "\n";
        auto installResult = svcMgr.install(driverPath, config.serviceName);
        if (installResult.isErr()) {
            logger.error("Failed to load driver: " + installResult.error().message);
            if (dseActive) { bypass->restore(dseInfo); bypass->cleanup(); }
            pause(); return 1;
        }
    }

    Sleep(1000);

    std::cout << "\n  > Launching game...\n";
    auto gameResult = ProcessLauncher::launch(config.gamePath, config.gamePath.parent_path());

    std::cout << "\n  > Unloading hypervisor driver...\n";
    svcMgr.unload(config.serviceName);

    if (dseActive && bypass) {
        std::cout << "  > Restoring DSE...\n";
        bypass->restore(dseInfo);
        bypass->cleanup();
    }

    if (gameResult.isErr()) {
        logger.error("Game did not launch successfully.");
        pause(); return 1;
    }

    logger.ok("Session complete. Driver unloaded cleanly, DSE restored.");
    Sleep(2000);
    return 0;
}
