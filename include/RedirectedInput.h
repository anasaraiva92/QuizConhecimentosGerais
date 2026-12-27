#ifndef QUIZ_REDIRECTED_INPUT_H
#define QUIZ_REDIRECTED_INPUT_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <cstddef>
#include "MonotonicDeadline.h"
namespace quiz {
enum class PipeReadStatus {
    Line,
    Timeout,
    EndOfInput,
    InputError,
    UnsupportedInput,
    TooLong,
    InvalidTimer
};
struct PipeReadResult {
    PipeReadStatus status;
    std::string text;
    DWORD error = ERROR_SUCCESS;
    bool endOfInputAfterLine = false;
};
class RedirectedInput {
public:
    explicit RedirectedInput(HANDLE input) noexcept;
    RedirectedInput(const RedirectedInput&) = delete;
    RedirectedInput& operator=(const RedirectedInput&) = delete;
    PipeReadResult readLine(
        const MonotonicDeadline& timer
    );
    static constexpr std::size_t MaxLineBytes = 1024;
private:
    HANDLE input_;
    bool discardPending_ = false;
};
}
#endif