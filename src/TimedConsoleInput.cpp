#include "TimedConsoleInput.h"
#include <chrono>
#include <utility>
namespace quiz {
TimedConsoleInput::TimedConsoleInput(
    HANDLE input
) noexcept : input_(input) {}
ConsoleReadResult TimedConsoleInput::readLine(
    const MonotonicDeadline& timer
) {
    using Clock = MonotonicDeadline::Clock;
    using namespace std::chrono;
    editor_.reset();
    if (!timer.started()) {
        return {ConsoleReadStatus::InvalidTimer, {}};
    }
    if (input_ == nullptr ||
        input_ == INVALID_HANDLE_VALUE) {
        return {
            ConsoleReadStatus::InputError,
            {},
            ERROR_INVALID_HANDLE
        };
    }
    DWORD mode = 0;
    if (!GetConsoleMode(input_, &mode)) {
        const DWORD error = GetLastError();
        if (GetFileType(input_) == FILE_TYPE_PIPE ||
            GetFileType(input_) == FILE_TYPE_DISK) {
            return {
                ConsoleReadStatus::UnsupportedInput,
                {},
                error
            };
        }
        return {
            ConsoleReadStatus::InputError,
            {},
            error
        };
    }
    const auto finish = [&](
        ConsoleReadStatus status,
        DWORD error = ERROR_SUCCESS
    ) -> ConsoleReadResult {
        editor_.reset();
        return {status, {}, error};
    };
    for (;;) {
        const auto now = Clock::now();
        if (timer.expired(now)) {
            return finish(ConsoleReadStatus::Timeout);
        }
        DWORD waitMs = INFINITE;
        const auto remaining = timer.remaining(now);
        if (remaining.has_value()) {
            const auto ms =
                ceil<milliseconds>(*remaining).count();
            waitMs = static_cast<DWORD>(
                ms > 0 ? ms : 1
            );
        }
        const DWORD waitResult =
            WaitForSingleObject(input_, waitMs);
        if (waitResult == WAIT_TIMEOUT) {
            continue;
        }
        if (waitResult != WAIT_OBJECT_0) {
            const DWORD error =
                waitResult == WAIT_FAILED
                    ? GetLastError()
                    : ERROR_GEN_FAILURE;
            return finish(
                ConsoleReadStatus::InputError,
                error
            );
        }
        if (timer.expired(Clock::now())) {
            return finish(ConsoleReadStatus::Timeout);
        }
        DWORD available = 0;
        if (!GetNumberOfConsoleInputEvents(
                input_,
                &available)) {
            return finish(
                ConsoleReadStatus::InputError,
                GetLastError()
            );
        }
        if (available == 0) {
            continue;
        }
        INPUT_RECORD event{};
        DWORD received = 0;
        if (!ReadConsoleInputW(
                input_,
                &event,
                1,
                &received)) {
            return finish(
                ConsoleReadStatus::InputError,
                GetLastError()
            );
        }
        if (received == 0) {
            continue;
        }
        const auto observed = Clock::now();
        if (timer.expired(observed)) {
            // Preserve Enter release/hold tracking,
            // but never return an expired response.
            editor_.process(event);
            return finish(ConsoleReadStatus::Timeout);
        }
        auto result = editor_.process(event);
        switch (result.status) {
        case ConsoleEditStatus::Line:
            return {
                ConsoleReadStatus::Line,
                std::move(result.text)
            };
        case ConsoleEditStatus::Cancelled:
            return finish(
                ConsoleReadStatus::Cancelled
            );
        case ConsoleEditStatus::EndOfInput:
            return finish(
                ConsoleReadStatus::EndOfInput
            );
        case ConsoleEditStatus::TooLong:
            return finish(
                ConsoleReadStatus::TooLong
            );
        case ConsoleEditStatus::Pending:
        case ConsoleEditStatus::Ignored:
            break;
        }
    }
}
}