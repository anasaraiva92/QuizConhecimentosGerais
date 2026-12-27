#ifndef QUIZ_TIMED_CONSOLE_INPUT_H
#define QUIZ_TIMED_CONSOLE_INPUT_H
#include "ConsoleLineEditor.h"
#include "MonotonicDeadline.h"
namespace quiz {
enum class ConsoleReadStatus {
    Line,
    Timeout,
    Cancelled,
    EndOfInput,
    InputError,
    UnsupportedInput,
    TooLong,
    InvalidTimer
};
struct ConsoleReadResult {
    ConsoleReadStatus status;
    std::wstring text;
    DWORD error = ERROR_SUCCESS;
};
class TimedConsoleInput {
public:
    explicit TimedConsoleInput(HANDLE input) noexcept;
    TimedConsoleInput(const TimedConsoleInput&) = delete;
    TimedConsoleInput& operator=(const TimedConsoleInput&) = delete;
    ConsoleReadResult readLine(
        const MonotonicDeadline& timer
    );
private:
    HANDLE input_;
    ConsoleLineEditor editor_;
};
}
#endif