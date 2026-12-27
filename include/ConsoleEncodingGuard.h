#ifndef QUIZ_CONSOLE_ENCODING_GUARD_H
#define QUIZ_CONSOLE_ENCODING_GUARD_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
namespace quiz {
class ConsoleEncodingGuard {
public:
    ConsoleEncodingGuard() noexcept = default;
    ~ConsoleEncodingGuard() noexcept;
    ConsoleEncodingGuard(
        const ConsoleEncodingGuard&
    ) = delete;
    ConsoleEncodingGuard& operator=(
        const ConsoleEncodingGuard&
    ) = delete;
    ConsoleEncodingGuard(
        ConsoleEncodingGuard&&
    ) = delete;
    ConsoleEncodingGuard& operator=(
        ConsoleEncodingGuard&&
    ) = delete;
    bool activate() noexcept;
    bool restore() noexcept;
    bool active() const noexcept;
    UINT originalCodePage() const noexcept;
    DWORD lastError() const noexcept;
private:
    UINT original_ = 0;
    DWORD error_ = ERROR_SUCCESS;
    bool active_ = false;
};
}
#endif