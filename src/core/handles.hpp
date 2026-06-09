#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsvc.h>

namespace j4va {

template<typename HandleT, auto Deleter>
class ScopedHandle {
    HandleT handle_;
    bool owned_;

public:
    explicit ScopedHandle(HandleT h = nullptr) : handle_(h), owned_(h != nullptr && h != INVALID_HANDLE_VALUE) {}
    ~ScopedHandle() { close(); }

    ScopedHandle(ScopedHandle&& other) noexcept : handle_(other.handle_), owned_(other.owned_) {
        other.handle_ = nullptr;
        other.owned_ = false;
    }
    ScopedHandle& operator=(ScopedHandle&& other) noexcept {
        if (this != &other) {
            close();
            handle_ = other.handle_;
            owned_ = other.owned_;
            other.handle_ = nullptr;
            other.owned_ = false;
        }
        return *this;
    }

    ScopedHandle(const ScopedHandle&) = delete;
    ScopedHandle& operator=(const ScopedHandle&) = delete;

    HandleT get() const { return handle_; }
    operator HandleT() const { return handle_; }
    explicit operator bool() const { return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE; }
    HandleT release() {
        HandleT h = handle_;
        handle_ = nullptr;
        owned_ = false;
        return h;
    }

    void reset(HandleT h = nullptr) {
        close();
        handle_ = h;
        owned_ = (h != nullptr && h != INVALID_HANDLE_VALUE);
    }

private:
    void close() {
        if (owned_ && handle_ && handle_ != INVALID_HANDLE_VALUE) {
            Deleter(handle_);
        }
        handle_ = nullptr;
        owned_ = false;
    }
};

inline BOOL CloseServiceHandleSafe(SC_HANDLE h) { return CloseServiceHandle(h); }

using FileHandle    = ScopedHandle<HANDLE, &CloseHandle>;
using ServiceHandle = ScopedHandle<SC_HANDLE, &CloseServiceHandleSafe>;

} // namespace j4va
