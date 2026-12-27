#pragma once

#include <cstdint>

namespace quiz {

enum class GameplaySpeechPhase {
    MainMenu,
    Rules,
    SavedScores,
    PlayerIdentification,
    LevelSelection,
    QuestionPreparation,
    AwaitingAnswer,
    AnswerEvaluation,
    ShowingResult,
    LevelCompleted,
    PlayerChanged,
    FinalRanking
};

struct GameplaySpeechContext {
    std::uint64_t id = 0;
    GameplaySpeechPhase phase = GameplaySpeechPhase::MainMenu;
    std::uint64_t player = 0;
    std::uint64_t level = 0;
    std::uint64_t question = 0;
};

class GameplaySpeechContextTracker {
public:
    GameplaySpeechContextTracker() noexcept = default;
    GameplaySpeechContextTracker(const GameplaySpeechContextTracker&) = delete;
    GameplaySpeechContextTracker& operator=(const GameplaySpeechContextTracker&) = delete;

    GameplaySpeechContext begin(
        GameplaySpeechPhase phase,
        std::uint64_t player = 0,
        std::uint64_t level = 0,
        std::uint64_t question = 0);

    GameplaySpeechContext current() const noexcept;
    bool active() const noexcept;
    bool matches(std::uint64_t id) const noexcept;
    void close() noexcept;

private:
    std::uint64_t sequence_ = 0;
    GameplaySpeechContext current_{};
};

}
