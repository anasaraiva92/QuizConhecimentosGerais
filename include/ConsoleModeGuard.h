#ifndef QUIZ_CONSOLE_MODE_GUARD_H
#define QUIZ_CONSOLE_MODE_GUARD_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
namespace quiz {
class ConsoleModeGuard {
public:
    explicit ConsoleModeGuard(
        HANDLE input
    ) noexcept;
    ~ConsoleModeGuard() noexcept;
    ConsoleModeGuard(
        const ConsoleModeGuard&
    ) = delete;
    ConsoleModeGuard& operator=(
        const ConsoleModeGuard&
    ) = delete;
    ConsoleModeGuard(
        ConsoleModeGuard&&
    ) = delete;
    ConsoleModeGuard& operator=(
        ConsoleModeGuard&&
    ) = delete;
    bool activate() noexcept;
    bool restore() noexcept;
    bool active() const noexcept;
    DWORD originalMode() const noexcept;
    DWORD configuredMode() const noexcept;
    DWORD lastError() const noexcept;
    static DWORD eventMode(
        DWORD original
    ) noexcept;
private:
    HANDLE input_;
    DWORD original_ = 0;
    DWORD configured_ = 0;
    DWORD error_ = ERROR_SUCCESS;
    bool active_ = false;
};
}
#endif