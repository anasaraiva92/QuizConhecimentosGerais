#pragma once

#include "MessagePresenter.h"
#include "GameplaySpeechContext.h"
#include "SpeechPriority.h"

namespace quiz {

constexpr SpeechCategory classifyGameplayMessage(
    MessageKind kind,
    GameplaySpeechPhase phase,
    bool explicitRepeat = false) noexcept {

    if (kind == MessageKind::Error) {
        return SpeechCategory::CriticalError;
    }

    if (explicitRepeat) {
        return SpeechCategory::ExplicitRepeat;
    }

    switch (kind) {
        case MessageKind::Question:
            return SpeechCategory::QuestionBlock;

        case MessageKind::Result:
            return SpeechCategory::Result;

        case MessageKind::Score:
            return SpeechCategory::Score;

        case MessageKind::Warning:
            return SpeechCategory::Warning;

        case MessageKind::Menu:
            return SpeechCategory::Menu;

        case MessageKind::Prompt:
            if (phase == GameplaySpeechPhase::PlayerChanged ||
                phase == GameplaySpeechPhase::PlayerIdentification) {
                return SpeechCategory::PlayerChange;
            }
            return SpeechCategory::Menu;

        case MessageKind::Information:
            return SpeechCategory::Supplemental;

        case MessageKind::Error:
            return SpeechCategory::CriticalError;
    }

    return SpeechCategory::Supplemental;
}

constexpr bool directGameplaySpeechEnabled(
    MessageKind kind) noexcept {
    return kind == MessageKind::Menu ||
           kind == MessageKind::Warning ||
           kind == MessageKind::Error ||
           kind == MessageKind::Question ||
           kind == MessageKind::Result;
}

}
