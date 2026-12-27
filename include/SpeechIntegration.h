#pragma once

#include "PrioritySpeechQueue.h"
#include "SpeechRecovery.h"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace quiz {

class SpeechIntegration {
private:
    PrioritySpeechQueue queue_;
    SpeechRecovery recovery_;
    std::string context_;
    std::uint64_t generation_ = 0;
    bool dispatching_ = false;

    struct DispatchGuard {
        bool& flag;

        explicit DispatchGuard(bool& value) noexcept
            : flag(value) {
            flag = true;
        }

        ~DispatchGuard() {
            flag = false;
        }

        DispatchGuard(const DispatchGuard&) = delete;
        DispatchGuard& operator=(const DispatchGuard&) = delete;
    };

public:
    bool begin(std::string context) {
        if (context.empty()) {
            return false;
        }

        const bool changed = !matches(context);

        if (changed &&
            generation_ == std::numeric_limits<std::uint64_t>::max()) {
            close();
            return false;
        }

        if (!queue_.begin(context)) {
            return false;
        }

        context_ = std::move(context);

        if (changed) {
            ++generation_;
        }

        return true;
    }

    bool active() const noexcept {
        return !context_.empty() && queue_.active();
    }

    bool matches(std::string_view context) const noexcept {
        return active() &&
            std::string_view(context_) == context &&
            queue_.matches(context);
    }

    PriorityPushResult pushPrioritized(PrioritySpeechMessage entry) {
        if (!active()) {
            return PriorityPushResult::NoContext;
        }

        if (!matches(entry.message.context)) {
            return PriorityPushResult::StaleContext;
        }

        return queue_.push(std::move(entry));
    }

    bool push(SpeechMessage message) {
        return pushPrioritized({
            std::move(message),
            SpeechCategory::Menu,
            false
        }) == PriorityPushResult::Accepted;
    }

    void enable(bool enabled) {
        recovery_.enable(enabled);
    }

    std::size_t size() const noexcept {
        return queue_.size();
    }

    void close() noexcept {
        queue_.close();
        context_.clear();
    }

    std::optional<RecoveryResult> dispatch(
        const SpeechRecovery::Sink& console,
        const SpeechRecovery::Sink& speech) {

        if (!active() || dispatching_) {
            return std::nullopt;
        }

        DispatchGuard guard(dispatching_);

        auto entry = queue_.pop();

        if (!entry) {
            return std::nullopt;
        }

        const auto& message = entry->message;

        if (!matches(message.context)) {
            RecoveryResult result;
            result.stale = true;
            return result;
        }

        const std::string expected = message.context;
        const auto expectedGeneration = generation_;

        const auto valid = [&]() noexcept {
            return matches(expected) &&
                generation_ == expectedGeneration;
        };

        return recovery_.present(
            expected,
            expected,
            message.text,
            console,
            speech,
            valid
        );
    }
};

}
