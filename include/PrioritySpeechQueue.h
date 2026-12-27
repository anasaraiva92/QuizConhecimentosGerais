#pragma once

#include "SpeechPriority.h"
#include "SpeechQueue.h"
#include "SpeechUnicode.h"
#include <cstddef>
#include <deque>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace quiz {

struct PrioritySpeechMessage {
    SpeechMessage message;
    SpeechCategory category = SpeechCategory::Menu;
    bool barrier = false;

    SpeechPriority priority() const noexcept {
        return priorityFor(category);
    }

    bool isBarrier() const noexcept {
        return barrier || semanticBarrierFor(category);
    }
};

enum class PriorityPushResult {
    Accepted,
    NoContext,
    StaleContext,
    InvalidCategory,
    InvalidText,
    Duplicate,
    Full,
    HistoryFull
};

class PrioritySpeechQueue {
public:
    static constexpr std::size_t capacity = SpeechQueue::capacity;
    static constexpr std::size_t historyCapacity = 256;

    bool begin(std::string context) {
        if (context.empty() || context.size() > 256 ||
            context.find(char(0)) != std::string::npos) {
            return false;
        }

        if (context != context_) {
            pending_.clear();
            seen_.clear();
            context_ = std::move(context);
        }

        return true;
    }

    bool active() const noexcept {
        return !context_.empty();
    }

    bool matches(std::string_view context) const noexcept {
        return active() && std::string_view(context_) == context;
    }

    std::size_t size() const noexcept {
        return pending_.size();
    }

    bool empty() const noexcept {
        return pending_.empty();
    }

    PriorityPushResult push(PrioritySpeechMessage entry) {
        if (!active()) {
            return PriorityPushResult::NoContext;
        }

        if (!matches(entry.message.context)) {
            return PriorityPushResult::StaleContext;
        }

        if (!validSpeechCategory(entry.category)) {
            return PriorityPushResult::InvalidCategory;
        }

        if (!speechUnicode(entry.message.text)) {
            return PriorityPushResult::InvalidText;
        }

        const bool repeat = entry.message.repeat ||
            entry.category == SpeechCategory::ExplicitRepeat;

        entry.message.repeat = repeat;

        const bool known = seen_.count(entry.message.text) != 0;

        if (!repeat && known) {
            return PriorityPushResult::Duplicate;
        }

        if (pending_.size() >= capacity) {
            return PriorityPushResult::Full;
        }

        if (!known && seen_.size() >= historyCapacity) {
            return PriorityPushResult::HistoryFull;
        }

        const auto inserted = seen_.insert(entry.message.text);

        try {
            pending_.push_back(std::move(entry));
        } catch (...) {
            if (inserted.second) {
                seen_.erase(inserted.first);
            }
            throw;
        }

        return PriorityPushResult::Accepted;
    }

    std::optional<PrioritySpeechMessage> pop() {
        if (!active() || pending_.empty()) {
            return std::nullopt;
        }

        auto selected = pending_.begin();

        if (!selected->isBarrier()) {
            for (auto it = pending_.begin(); it != pending_.end(); ++it) {
                if (it->isBarrier()) {
                    break;
                }

                if (static_cast<unsigned>(it->priority()) >
                    static_cast<unsigned>(selected->priority())) {
                    selected = it;
                }
            }
        }

        auto result = std::move(*selected);
        pending_.erase(selected);
        return result;
    }

    void close() noexcept {
        pending_.clear();
        seen_.clear();
        context_.clear();
    }

private:
    std::deque<PrioritySpeechMessage> pending_;
    std::set<std::string> seen_;
    std::string context_;
};

}
