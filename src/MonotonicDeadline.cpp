#include "MonotonicDeadline.h"
namespace quiz {
bool MonotonicDeadline::start(
    TimePoint now,
    std::optional<int> seconds
) noexcept {
    if (started_) {
        return false;
    }
    if (seconds.has_value()) {
        if (*seconds < 5 || *seconds > 300) {
            return false;
        }
        const auto duration =
            std::chrono::duration_cast<Duration>(
                std::chrono::seconds(*seconds)
            );
        if (now > TimePoint::max() - duration) {
            return false;
        }
        deadline_ = now + duration;
    } else {
        deadline_.reset();
    }
    start_ = now;
    started_ = true;
    unlimited_ = !seconds.has_value();
    return true;
}
void MonotonicDeadline::reset() noexcept {
    started_ = false;
    unlimited_ = false;
    start_ = TimePoint{};
    deadline_.reset();
}
bool MonotonicDeadline::started() const noexcept {
    return started_;
}
bool MonotonicDeadline::unlimited() const noexcept {
    return started_ && unlimited_;
}
bool MonotonicDeadline::expired(
    TimePoint now
) const noexcept {
    return started_
        && deadline_.has_value()
        && now >= *deadline_;
}
bool MonotonicDeadline::accepts(
    TimePoint receivedAt
) const noexcept {
    if (!started_ || receivedAt < start_) {
        return false;
    }
    return unlimited_
        || (deadline_.has_value()
            && receivedAt < *deadline_);
}
std::optional<MonotonicDeadline::Duration>
MonotonicDeadline::remaining(
    TimePoint now
) const noexcept {
    if (!started_ || unlimited_) {
        return std::nullopt;
    }
    if (now < start_) {
        now = start_;
    }
    if (now >= *deadline_) {
        return Duration::zero();
    }
    return *deadline_ - now;
}
std::optional<int>
MonotonicDeadline::remainingSeconds(
    TimePoint now
) const noexcept {
    const auto value = remaining(now);
    if (!value.has_value()) {
        return std::nullopt;
    }
    return static_cast<int>(
        std::chrono::ceil<std::chrono::seconds>(
            *value
        ).count()
    );
}
std::optional<MonotonicDeadline::TimePoint>
MonotonicDeadline::deadline() const noexcept {
    return deadline_;
}
}