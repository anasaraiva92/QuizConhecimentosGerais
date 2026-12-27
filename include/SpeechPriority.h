#pragma once

#include <cstdint>

namespace quiz {

enum class SpeechPriority : std::uint8_t {
    Low = 1,
    Normal = 2,
    High = 3,
    Critical = 4
};

enum class SpeechCategory : std::uint8_t {
    CriticalError,
    Result,
    PlayerChange,
    QuestionBlock,
    ExplicitRepeat,
    Warning,
    Score,
    Menu,
    Supplemental
};

constexpr bool validSpeechPriority(SpeechPriority priority) noexcept {
    switch (priority) {
        case SpeechPriority::Low:
        case SpeechPriority::Normal:
        case SpeechPriority::High:
        case SpeechPriority::Critical:
            return true;
    }
    return false;
}

constexpr bool validSpeechCategory(SpeechCategory category) noexcept {
    switch (category) {
        case SpeechCategory::CriticalError:
        case SpeechCategory::Result:
        case SpeechCategory::PlayerChange:
        case SpeechCategory::QuestionBlock:
        case SpeechCategory::ExplicitRepeat:
        case SpeechCategory::Warning:
        case SpeechCategory::Score:
        case SpeechCategory::Menu:
        case SpeechCategory::Supplemental:
            return true;
    }
    return false;
}

constexpr SpeechPriority priorityFor(SpeechCategory category) noexcept {
    switch (category) {
        case SpeechCategory::CriticalError:
            return SpeechPriority::Critical;
        case SpeechCategory::Result:
        case SpeechCategory::PlayerChange:
        case SpeechCategory::QuestionBlock:
        case SpeechCategory::ExplicitRepeat:
            return SpeechPriority::High;
        case SpeechCategory::Warning:
        case SpeechCategory::Score:
        case SpeechCategory::Menu:
            return SpeechPriority::Normal;
        case SpeechCategory::Supplemental:
            return SpeechPriority::Low;
    }
    return SpeechPriority::Normal;
}

constexpr bool semanticBarrierFor(SpeechCategory category) noexcept {
    switch (category) {
        case SpeechCategory::Result:
        case SpeechCategory::PlayerChange:
        case SpeechCategory::QuestionBlock:
        case SpeechCategory::ExplicitRepeat:
        case SpeechCategory::Menu:
            return true;
        default:
            return false;
    }
}

}
