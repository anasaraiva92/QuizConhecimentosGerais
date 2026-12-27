#include "RedirectedInput.h"
#include <chrono>
#include <thread>
#include <algorithm>
#include <utility>
namespace quiz {
RedirectedInput::RedirectedInput(
    HANDLE input
) noexcept : input_(input) {}
PipeReadResult RedirectedInput::readLine(
    const MonotonicDeadline& timer
) {
    using Clock = MonotonicDeadline::Clock;
    using namespace std::chrono;
    if (!timer.started()) {
        return {PipeReadStatus::InvalidTimer, {}};
    }
    if (input_ == nullptr ||
        input_ == INVALID_HANDLE_VALUE) {
        return {
            PipeReadStatus::InputError,
            {},
            ERROR_INVALID_HANDLE
        };
    }
    SetLastError(ERROR_SUCCESS);
    const DWORD type = GetFileType(input_);
    if (type == FILE_TYPE_UNKNOWN &&
        GetLastError() != ERROR_SUCCESS) {
        return {
            PipeReadStatus::InputError,
            {},
            GetLastError()
        };
    }
    if (type != FILE_TYPE_PIPE) {
        return {PipeReadStatus::UnsupportedInput, {}};
    }
    std::string line;
    bool tooLong = false;
    const auto finishLine = [&](bool eof = false) -> PipeReadResult {
        if (tooLong) {
            return {PipeReadStatus::TooLong, {}, ERROR_SUCCESS, eof};
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        return {
            PipeReadStatus::Line,
            std::move(line),
            ERROR_SUCCESS,
            eof
        };
    };
    for (;;) {
        const auto now = Clock::now();
        if (timer.expired(now)) {
            if (!line.empty() || tooLong) {
                discardPending_ = true;
            }
            return {PipeReadStatus::Timeout, {}};
        }
        DWORD available = 0;
        if (!PeekNamedPipe(
                input_,
                nullptr,
                0,
                nullptr,
                &available,
                nullptr)) {
            const DWORD error = GetLastError();
            if (error == ERROR_BROKEN_PIPE ||
                error == ERROR_HANDLE_EOF ||
                error == ERROR_NO_DATA) {
                if (timer.expired(Clock::now())) {
                    return {PipeReadStatus::Timeout, {}};
                }
                if (discardPending_) {
                    discardPending_ = false;
                    return {PipeReadStatus::EndOfInput, {}};
                }
                if (!line.empty() || tooLong) {
                    return finishLine(true);
                }
                return {PipeReadStatus::EndOfInput, {}};
            }
            return {
                PipeReadStatus::InputError,
                {},
                error
            };
        }
        if (available == 0) {
            auto pause = duration_cast<Clock::duration>(
                milliseconds(5)
            );
            const auto remaining = timer.remaining(
                Clock::now()
            );
            if (remaining.has_value()) {
                pause = std::min(pause, *remaining);
            }
            if (pause > Clock::duration::zero()) {
                std::this_thread::sleep_for(pause);
            }
            continue;
        }
        char byte = '\0';
        DWORD received = 0;
        if (!ReadFile(
                input_,
                &byte,
                1,
                &received,
                nullptr)) {
            const DWORD error = GetLastError();
            if (error == ERROR_BROKEN_PIPE ||
                error == ERROR_HANDLE_EOF ||
                error == ERROR_NO_DATA) {
                if (timer.expired(Clock::now())) {
                    return {PipeReadStatus::Timeout, {}};
                }
                if (discardPending_) {
                    discardPending_ = false;
                    return {PipeReadStatus::EndOfInput, {}};
                }
                if (!line.empty() || tooLong) {
                    return finishLine(true);
                }
                return {PipeReadStatus::EndOfInput, {}};
            }
            return {
                PipeReadStatus::InputError,
                {},
                error
            };
        }
        if (received == 0) {
            std::this_thread::sleep_for(
                milliseconds(1)
            );
            continue;
        }
        if (timer.expired(Clock::now())) {
            discardPending_ = byte != '\n';
            return {PipeReadStatus::Timeout, {}};
        }
        if (discardPending_) {
            if (byte == '\n') {
                discardPending_ = false;
            }
            continue;
        }
        if (byte == '\n') {
            return finishLine();
        }
        if (line.size() >= MaxLineBytes) {
            tooLong = true;
        } else if (!tooLong) {
            line.push_back(byte);
        }
    }
}
}