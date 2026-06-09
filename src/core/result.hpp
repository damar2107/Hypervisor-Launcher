#pragma once
#include <string>
#include <variant>
#include <cstdint>

#ifdef _WIN32
#include <windows.h>
#endif

namespace j4va {

struct Error {
    DWORD code = 0;
    std::string message;

    Error() = default;
    Error(DWORD c, std::string msg) : code(c), message(std::move(msg)) {}

    static Error lastWin32(const std::string& context) {
        DWORD c = GetLastError();
        return Error(c, context + " (0x" + toHex(c) + ")");
    }

private:
    static std::string toHex(DWORD v) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%lX", v);
        return buf;
    }
};

template<typename T>
class Result {
    std::variant<T, Error> value_;

public:
    static Result ok(T val) {
        Result r;
        r.value_ = std::move(val);
        return r;
    }
    static Result err(DWORD code, const std::string& msg) {
        Result r;
        r.value_ = Error(code, msg);
        return r;
    }
    static Result err(Error e) {
        Result r;
        r.value_ = std::move(e);
        return r;
    }
    bool isOk()  const { return std::holds_alternative<T>(value_); }
    bool isErr() const { return std::holds_alternative<Error>(value_); }

    const T& value() const { return std::get<T>(value_); }
    T& value() { return std::get<T>(value_); }

    const Error& error() const { return std::get<Error>(value_); }

    T valueOr(T fallback) const {
        if (isOk()) return value();
        return fallback;
    }
};

template<>
class Result<void> {
    std::variant<std::monostate, Error> value_;

public:
    static Result ok() {
        Result r;
        r.value_ = std::monostate{};
        return r;
    }
    static Result err(DWORD code, const std::string& msg) {
        Result r;
        r.value_ = Error(code, msg);
        return r;
    }
    static Result err(Error e) {
        Result r;
        r.value_ = std::move(e);
        return r;
    }

    bool isOk()  const { return std::holds_alternative<std::monostate>(value_); }
    bool isErr() const { return std::holds_alternative<Error>(value_); }
    const Error& error() const { return std::get<Error>(value_); }
};

} // namespace j4va
