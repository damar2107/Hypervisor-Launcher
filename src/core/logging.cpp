#include "logging.hpp"
#include <iostream>
#include <cstring>

namespace j4va {

void ConsoleLogger::info(const std::string& msg) {
    std::cout << "[*] " << msg << "\n";
}

void ConsoleLogger::ok(const std::string& msg) {
    std::cout << "[+] " << msg << "\n";
}

void ConsoleLogger::warn(const std::string& msg) {
    std::cout << "[!] " << msg << "\n";
}

void ConsoleLogger::error(const std::string& msg) {
    std::cout << "[-] " << msg << "\n";
}

void ConsoleLogger::section(const std::string& msg) {
    std::cout << "[>] " << msg << "\n";
}

void dseLogAdapter(ILogger& logger, const char* level, const char* message) {
    std::string m = message ? message : "";
    if (!level || std::strcmp(level, "INFO") == 0) { logger.info(m); return; }
    if (std::strcmp(level, "OK")   == 0) { logger.ok(m);    return; }
    if (std::strcmp(level, "WARN") == 0) { logger.warn(m);  return; }
    if (std::strcmp(level, "ERR")  == 0) { logger.error(m); return; }
    logger.info(m);
}

} // namespace j4va
