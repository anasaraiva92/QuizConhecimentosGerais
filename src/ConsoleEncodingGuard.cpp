#include "ConsoleEncodingGuard.h"
namespace quiz {
ConsoleEncodingGuard::~ConsoleEncodingGuard() noexcept {
    restore();
}
bool ConsoleEncodingGuard::activate() noexcept {
    if (active_) {
        error_ = ERROR_SUCCESS;
        return true;
    }
    original_ = GetConsoleOutputCP();
    if (original_ == 0) {
        error_ = GetLastError();
        if (error_ == ERROR_SUCCESS) {
            error_ = ERROR_INVALID_HANDLE;
        }
        return false;
    }
    if (original_ != CP_UTF8) {
        if (!SetConsoleOutputCP(CP_UTF8)) {
            error_ = GetLastError();
            return false;
        }
    }
    active_ = true;
    error_ = ERROR_SUCCESS;
    return true;
}
bool ConsoleEncodingGuard::restore() noexcept {
    if (!active_) {
        error_ = ERROR_SUCCESS;
        return true;
    }
    if (GetConsoleOutputCP() != original_) {
        if (!SetConsoleOutputCP(original_)) {
            error_ = GetLastError();
            return false;
        }
    }
    active_ = false;
    error_ = ERROR_SUCCESS;
    return true;
}
bool ConsoleEncodingGuard::active() const noexcept {
    return active_;
}
UINT ConsoleEncodingGuard::originalCodePage() const noexcept {
    return original_;
}
DWORD ConsoleEncodingGuard::lastError() const noexcept {
    return error_;
}
}