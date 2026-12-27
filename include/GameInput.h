#ifndef QUIZ_GAME_INPUT_H
#define QUIZ_GAME_INPUT_H
#include "InputSelector.h"
#include "UnifiedInputResult.h"
#include "MonotonicDeadline.h"
#include <optional>
namespace quiz {
struct GameInputResult {
    InputStatus status;
    InputKind kind;
    std::string text;
    DWORD error = ERROR_SUCCESS;
    bool endOfInputAfterLine = false;
    bool hasLine() const noexcept;
};
class GameInput {
public:
    explicit GameInput(HANDLE input) noexcept;
    GameInput(const GameInput&) = delete;
    GameInput& operator=(const GameInput&) = delete;
    InputSelection selection() const noexcept;
    GameInputResult readLine(
        std::optional<int> seconds = std::nullopt
    );
    bool ended() const noexcept;
private:
    InputSelection selection_;
    RedirectedInput redirected_;
    TimedConsoleInput console_;
    bool ended_ = false;
};
}
#endif