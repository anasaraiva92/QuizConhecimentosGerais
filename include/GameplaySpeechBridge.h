#pragma once

#include "GameplaySpeechContext.h"
#include "SpeechIntegration.h"
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace quiz {

class GameplaySpeechBridge {
public:
    GameplaySpeechBridge() = default;
    GameplaySpeechBridge(const GameplaySpeechBridge&) = delete;
    GameplaySpeechBridge& operator=(const GameplaySpeechBridge&) = delete;

    GameplaySpeechContext begin(
        GameplaySpeechPhase phase,
        std::uint64_t player = 0,
        std::uint64_t level = 0,
        std::uint64_t question = 0) {

        const auto context = tracker_.begin(
            phase, player, level, question);

        try {
            if (!speech_.begin(key(context.id))) {
                throw std::runtime_error("Speech context rejected");
            }
        } catch (...) {
            tracker_.close();
            speech_.close();
            throw;
        }

        return context;
    }

    GameplaySpeechContext current() const noexcept {
        return tracker_.current();
    }

    bool active() const noexcept {
        return tracker_.active() && speech_.active();
    }

    bool push(std::uint64_t id, std::string text, bool repeat = false) {
        if (!active() || !tracker_.matches(id) || text.empty()) {
            return false;
        }

        return speech_.push({
            key(id), std::move(text), repeat
        });
    }

    PriorityPushResult pushPrioritized(
        std::uint64_t id,
        std::string text,
        SpeechCategory category,
        bool repeat = false,
        bool barrier = false) {

        if (!active()) {
            return PriorityPushResult::NoContext;
        }

        if (!tracker_.matches(id)) {
            return PriorityPushResult::StaleContext;
        }

        return speech_.pushPrioritized({
            {key(id), std::move(text), repeat},
            category,
            barrier
        });
    }

    std::size_t pending() const noexcept {
        return active() ? speech_.size() : 0;
    }

    void enable(bool enabled) {
        speech_.enable(enabled);
    }

    std::optional<RecoveryResult> dispatch(
        const SpeechRecovery::Sink& console,
        const SpeechRecovery::Sink& speech) {

        if (!active()) {
            return std::nullopt;
        }

        const auto context = tracker_.current();
        if (!speech_.matches(key(context.id))) {
            close();
            return std::nullopt;
        }

        return speech_.dispatch(console, speech);
    }

    void close() noexcept {
        tracker_.close();
        speech_.close();
    }

private:
    static std::string key(std::uint64_t id) {
        return "gameplay-" + std::to_string(id);
    }

    GameplaySpeechContextTracker tracker_;
    SpeechIntegration speech_;
};

}
