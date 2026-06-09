#include "config.hpp"
#include <fstream>
#include <algorithm>

namespace fs = std::filesystem;

namespace j4va {

void IniFile::trim(std::string& s) {
    const char* ws = " \t\r\n";
    s.erase(0, s.find_first_not_of(ws));
    auto e = s.find_last_not_of(ws);
    if (e != std::string::npos) s.erase(e + 1);
    else if (!s.empty()) s.clear();
}

void IniFile::toLower(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
}

bool IniFile::load(const fs::path& path) {
    std::ifstream f(path);
    if (!f.is_open()) return false;

    std::string line, section;
    while (std::getline(f, line)) {
        if (line.size() >= 3 &&
            (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF)
            line = line.substr(3);

        trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        if (line.front() == '[' && line.back() == ']') {
            section = line.substr(1, line.size() - 2);
            trim(section);
            toLower(section);
            continue;
        }

        auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        trim(key);
        trim(val);
        toLower(key);

        auto sc = val.find(';');
        if (sc != std::string::npos) val = val.substr(0, sc);
        auto hsh = val.find('#');
        if (hsh != std::string::npos) val = val.substr(0, hsh);
        trim(val);

        data_[section][key] = val;
    }
    return true;
}

std::string IniFile::get(const std::string& sec, const std::string& key,
                         const std::string& def) const {
    std::string sl = sec, kl = key;
    toLower(sl);
    toLower(kl);
    auto s = data_.find(sl);
    if (s == data_.end()) return def;
    auto k = s->second.find(kl);
    if (k == s->second.end()) return def;
    return k->second;
}

bool IniFile::has(const std::string& sec, const std::string& key) const {
    std::string sl = sec, kl = key;
    toLower(sl);
    toLower(kl);
    auto s = data_.find(sl);
    if (s == data_.end()) return false;
    return s->second.count(kl) > 0;
}

AppConfig loadConfig(const fs::path& iniPath) {
    AppConfig config;
    IniFile ini;
    if (!ini.load(iniPath)) return config;

    std::string gameExe = ini.get("game", "exe", "");
    if (!gameExe.empty()) {
        config.gamePath = resolvePath(gameExe, iniPath.parent_path());
    }

    std::string svcName = ini.get("driver", "service_name", "HVLauncher_Driver");
    config.serviceName = std::wstring(svcName.begin(), svcName.end());
    config.amdSys      = ini.get("driver", "amd_sys",      "SimpleSvm.sys");
    config.intelSys    = ini.get("driver", "intel_sys",     "hyperkd.sys");
    config.cpuOverride = ini.get("driver", "cpu_override",  "auto");

    return config;
}

void writeDefaultConfig(const fs::path& iniPath) {
    std::ofstream f(iniPath);
    if (!f.is_open()) return;
    f << "[Game]\n"
      << "; change this according to the hypervisor used\n"
      << "; put hypervisor-launcher.exe or steamclient_loader_x64.exe if available by default\n"
      << "; or enter the game exe name if there isn't one\n"
      << "exe = game.exe\n"
      << "\n"
      << "[Driver]\n"
      << "; change this according to the hypervisor used\n"
      << "; d3nuv0_denuvowo or d3nuv0\n"
      << "service_name = denuvowo\n"
      << "\n"
      << "; --- CPU Override (if auto detection fails) ---\n"
      << "; Valid values: auto, amd, intel\n"
      << "; Leave as 'auto' for automatic detection\n"
      << "cpu_override = auto\n"
      << "\n"
      << "; --- Driver file names inside driver_amd\\ and driver_intel\\ ---\n"
      << "; You can rename the .sys files to anything - just update these.\n"
      << "amd_sys   = SimpleSvm.sys\n"
      << "intel_sys = hyperkd.sys\n";
}

fs::path resolvePath(const std::string& raw, const fs::path& base) {
    fs::path p(raw);
    if (p.is_absolute()) return p;
    return base / p;
}

fs::path resolveDriverPath(const AppConfig& config, CpuVendor cpu,
                            const fs::path& baseDir) {
    switch (cpu) {
        case CpuVendor::AMD:
            return baseDir / "driver_amd" / config.amdSys;
        case CpuVendor::Intel:
            return baseDir / "driver_intel" / config.intelSys;
        default:
            return {};
    }
}

} // namespace j4va
