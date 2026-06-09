#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <map>
#include <filesystem>

#include "../core/platform.hpp"

namespace j4va {
struct AppConfig {
    std::filesystem::path gamePath;
    std::wstring serviceName;
    std::string amdSys = "SimpleSvm.sys";
    std::string intelSys = "hyperkd.sys";
    std::string cpuOverride = "auto";
};

class IniFile {
public:
    using SectionMap = std::map<std::string, std::string>;

    bool load(const std::filesystem::path& path);

    std::string get(const std::string& sec, const std::string& key,
                    const std::string& def = "") const;
    bool has(const std::string& sec, const std::string& key) const;

    const std::map<std::string, SectionMap>& sections() const { return data_; }

private:
    std::map<std::string, SectionMap> data_;

    static void trim(std::string& s);
    static void toLower(std::string& s);
};

AppConfig loadConfig(const std::filesystem::path& iniPath);

void writeDefaultConfig(const std::filesystem::path& iniPath);

std::filesystem::path resolvePath(const std::string& raw, const std::filesystem::path& base);

std::filesystem::path resolveDriverPath(const AppConfig& config, CpuVendor cpu,
                                         const std::filesystem::path& baseDir);

} // namespace j4va
