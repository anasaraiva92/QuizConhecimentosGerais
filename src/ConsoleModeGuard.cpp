#include "ConsoleModeGuard.h"
namespace quiz {
ConsoleModeGuard::ConsoleModeGuard(
    HANDLE input
) noexcept : input_(input) {}
ConsoleModeGuard::~ConsoleModeGuard() noexcept {
    restore();
}
DWORD ConsoleModeGuard::eventMode(
    DWORD original
) noexcept {
    DWORD mode = original;
    mode &= ~static_cast<DWORD>(
        ENABLE_LINE_INPUT |
        ENABLE_ECHO_INPUT |
        ENABLE_QUICK_EDIT_MODE |
        ENABLE_MOUSE_INPUT |
        ENABLE_VIRTUAL_TERMINAL_INPUT
    );
    mode |= ENABLE_EXTENDED_FLAGS;
    // Preserve processed input and other
    // unrelated flags from the original mode.
    return mode;
}
bool ConsoleModeGuard::activate() noexcept {
    if (active_) {
        error_ = ERROR_ALREADY_EXISTS;
        return false;
    }
    if (input_ == nullptr ||
        input_ == INVALID_HANDLE_VALUE) {
        error_ = ERROR_INVALID_HANDLE;
        return false;
    }
    // Reject console output handles and
    // other incompatible input sources.
    DWORD available = 0;
    if (!GetNumberOfConsoleInputEvents(
            input_,
            &available)) {
        error_ = GetLastError();
        return false;
    }
    DWORD original = 0;
    if (!GetConsoleMode(
            input_,
            &original)) {
        error_ = GetLastError();
        return false;
    }
    const DWORD configured =
        eventMode(original);
    if (!SetConsoleMode(
            input_,
            configured)) {
        error_ = GetLastError();
        return false;
    }
    original_ = original;
    configured_ = configured;
    active_ = true;
    error_ = ERROR_SUCCESS;
    return true;
}
bool ConsoleModeGuard::restore() noexcept {
    if (!active_) {
        error_ = ERROR_SUCCESS;
        return true;
    }
    if (!SetConsoleMode(
            input_,
            original_)) {
        error_ = GetLastError();
        return false;
    }
    active_ = false;
    error_ = ERROR_SUCCESS;
    return true;
}
bool ConsoleModeGuard::active() const noexcept {
    return active_;
}
DWORD ConsoleModeGuard::originalMode() const noexcept {
    return original_;
}
DWORD ConsoleModeGuard::configuredMode() const noexcept {
    return configured_;
}
DWORD ConsoleModeGuard::lastError() const noexcept {
    return error_;
}
}