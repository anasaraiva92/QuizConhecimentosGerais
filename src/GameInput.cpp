#include "GameInput.h"
namespace quiz {
bool GameInputResult::hasLine() const noexcept {
    return status == InputStatus::Line;
}
GameInput::GameInput(HANDLE input) noexcept
    : selection_(InputSelector::detect(input)),
      redirected_(input),
      console_(input) {
}
InputSelection GameInput::selection() const noexcept {
    return selection_;
}
bool GameInput::ended() const noexcept {
    return ended_;
}
GameInputResult GameInput::readLine(
    std::optional<int> seconds
) {
    const auto kind = selection_.kind;
    if (ended_) {
        return {
            InputStatus::EndOfInput,
            kind,
            {},
            ERROR_SUCCESS
        };
    }
    if (kind == InputKind::Missing ||
        kind == InputKind::Invalid) {
        return {
            InputStatus::InputError,
            kind,
            {},
            selection_.error
        };
    }
    if (!selection_.supportsTimedInput()) {
        return {
            InputStatus::UnsupportedInput,
            kind,
            {},
            ERROR_NOT_SUPPORTED
        };
    }
    MonotonicDeadline timer;
    if (!timer.start(
            MonotonicDeadline::Clock::now(),
            seconds)) {
        return {
            InputStatus::InvalidTimer,
            kind,
            {},
            ERROR_INVALID_PARAMETER
        };
    }
    const UnifiedInputResult result =
        kind == InputKind::Console
        ? unifyInput(console_.readLine(timer))
        : unifyInput(redirected_.readLine(timer));
    if (result.status == InputStatus::EndOfInput ||
        result.endOfInputAfterLine) {
        ended_ = true;
    }
    return {
        result.status,
        kind,
        result.text,
        result.error,
        result.endOfInputAfterLine
    };
}
}