#pragma once
#include <functional>
#include <string_view>

namespace quiz {

struct RecoveryResult {
    bool console = false;
    bool attempted = false;
    bool accepted = false;
    bool stale = false;
};

class SpeechRecovery {
    unsigned failures_ = 0;
    unsigned cooldown_ = 0;
    bool enabled_ = true;

public:
    using Sink = std::function<bool(std::string_view)>;
    using Validity = std::function<bool()>;

    void enable(bool value) noexcept {
        if (value != enabled_) {
            enabled_ = value;
            failures_ = cooldown_ = 0;
        }
    }

    unsigned failures() const noexcept {
        return failures_;
    }

    unsigned cooldown() const noexcept {
        return cooldown_;
    }

    RecoveryResult present(
        std::string_view context,
        std::string_view current,
        std::string_view text,
        const Sink& console,
        const Sink& speech,
        const Validity& valid = {}) {

        RecoveryResult r;

        const auto stillValid = [&]() noexcept {
            try {
                return !valid || valid();
            } catch (...) {
                return false;
            }
        };

        if (context.empty() || context != current ||
            text.empty() ||
            text.find('\0') != std::string_view::npos ||
            !stillValid()) {
            r.stale = true;
            return r;
        }

        try {
            r.console = console && console(text);
        } catch (...) {}

        if (!stillValid()) {
            r.stale = true;
            return r;
        }

        if (!enabled_) return r;

        if (cooldown_) {
            --cooldown_;
            return r;
        }

        r.attempted = true;

        try {
            r.accepted = speech && speech(text);
        } catch (...) {}

        if (enabled_) {
            if (r.accepted) {
                failures_ = 0;
                cooldown_ = 0;
            } else {
                if (failures_ < 3) ++failures_;
                cooldown_ = 1u << (failures_ - 1);
            }
        }

        if (!stillValid()) r.stale = true;

        return r;
    }
};

}
