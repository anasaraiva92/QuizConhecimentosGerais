#ifndef QUIZ_MONOTONIC_DEADLINE_H
#define QUIZ_MONOTONIC_DEADLINE_H
#include <chrono>
#include <optional>
namespace quiz {
class MonotonicDeadline {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = Clock::duration;
    MonotonicDeadline() = default;
    bool start(
        TimePoint now,
        std::optional<int> seconds
    ) noexcept;
    void reset() noexcept;
    bool started() const noexcept;
    bool unlimited() const noexcept;
    bool expired(TimePoint now) const noexcept;
    bool accepts(TimePoint receivedAt) const noexcept;
    std::optional<Duration> remaining(
        TimePoint now
    ) const noexcept;
    std::optional<int> remainingSeconds(
        TimePoint now
    ) const noexcept;
    std::optional<TimePoint> deadline() const noexcept;
private:
    bool started_ = false;
    bool unlimited_ = false;
    TimePoint start_{};
    std::optional<TimePoint> deadline_;
};
}
#endif