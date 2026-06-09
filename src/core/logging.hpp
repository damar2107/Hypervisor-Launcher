#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

namespace j4va {

class ILogger {
public:
    virtual ~ILogger() = default;
    virtual void info(const std::string& msg) = 0;
    virtual void ok(const std::string& msg) = 0;
    virtual void warn(const std::string& msg) = 0;
    virtual void error(const std::string& msg) = 0;
    virtual void section(const std::string& msg) = 0;
};

class ConsoleLogger : public ILogger {
public:
    void info(const std::string& msg) override;
    void ok(const std::string& msg) override;
    void warn(const std::string& msg) override;
    void error(const std::string& msg) override;
    void section(const std::string& msg) override;
};

} // namespace j4va
