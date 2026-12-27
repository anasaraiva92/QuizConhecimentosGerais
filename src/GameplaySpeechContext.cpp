#include "GameplaySpeechContext.h"
#include <limits>
#include <stdexcept>

namespace quiz {

GameplaySpeechContext GameplaySpeechContextTracker::begin(
    GameplaySpeechPhase phase,
    std::uint64_t player,
    std::uint64_t level,
    std::uint64_t question) {

    switch (phase) {
        case GameplaySpeechPhase::MainMenu:
        case GameplaySpeechPhase::Rules:
        case GameplaySpeechPhase::SavedScores:
        case GameplaySpeechPhase::PlayerIdentification:
        case GameplaySpeechPhase::LevelSelection:
        case GameplaySpeechPhase::QuestionPreparation:
        case GameplaySpeechPhase::AwaitingAnswer:
        case GameplaySpeechPhase::AnswerEvaluation:
        case GameplaySpeechPhase::ShowingResult:
        case GameplaySpeechPhase::LevelCompleted:
        case GameplaySpeechPhase::PlayerChanged:
        case GameplaySpeechPhase::FinalRanking:
            break;
        default:
            throw std::invalid_argument("Invalid speech phase");
    }

    if (sequence_ == std::numeric_limits<std::uint64_t>::max()) {
        throw std::overflow_error("Speech context limit reached");
    }

    ++sequence_;

    current_ = GameplaySpeechContext{
        sequence_, phase, player, level, question
    };

    return current_;
}

GameplaySpeechContext GameplaySpeechContextTracker::current() const noexcept {
    return current_;
}

bool GameplaySpeechContextTracker::active() const noexcept {
    return current_.id != 0;
}

bool GameplaySpeechContextTracker::matches(std::uint64_t id) const noexcept {
    return active() && current_.id == id;
}

void GameplaySpeechContextTracker::close() noexcept {
    current_ = GameplaySpeechContext{};
}

}
