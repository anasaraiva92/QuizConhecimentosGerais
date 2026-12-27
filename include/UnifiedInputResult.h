#ifndef QUIZ_UNIFIED_INPUT_RESULT_H
#define QUIZ_UNIFIED_INPUT_RESULT_H
#include "RedirectedInput.h"
#include "TimedConsoleInput.h"
namespace quiz {
enum class InputStatus {
    Line,
    Timeout,
    Cancelled,
    EndOfInput,
    InputError,
    UnsupportedInput,
    TooLong,
    InvalidTimer,
    InvalidEncoding
};
enum class InputSource {
    Redirected,
    Console
};
struct UnifiedInputResult {
    InputStatus status;
    InputSource source;
    std::string text;
    DWORD error = ERROR_SUCCESS;
    bool endOfInputAfterLine = false;
    bool hasLine() const noexcept;
    bool emptyLine() const noexcept;
};
UnifiedInputResult unifyInput(
    const PipeReadResult& result
);
UnifiedInputResult unifyInput(
    const ConsoleReadResult& result
);
}
#endif