#include "ConsoleLineEditor.h"
#include <utility>
namespace quiz {
static bool highSurrogate(wchar_t c) noexcept {
    return c >= 0xD800 && c <= 0xDBFF;
}
static bool lowSurrogate(wchar_t c) noexcept {
    return c >= 0xDC00 && c <= 0xDFFF;
}
ConsoleEditResult ConsoleLineEditor::process(
    const INPUT_RECORD& event
) {
    if (event.EventType != KEY_EVENT) {
        return {ConsoleEditStatus::Ignored, {}};
    }
    const auto& key = event.Event.KeyEvent;
    if (!key.bKeyDown) {
        if (key.wVirtualKeyCode == VK_RETURN) {
            enterHeld_ = false;
        }
        return {ConsoleEditStatus::Ignored, {}};
    }
    const auto modifiers = key.dwControlKeyState;
    const bool ctrl =
        (modifiers &
            (LEFT_CTRL_PRESSED |
             RIGHT_CTRL_PRESSED)) != 0;
    const bool alt =
        (modifiers &
            (LEFT_ALT_PRESSED |
             RIGHT_ALT_PRESSED)) != 0;
    if (ctrl && !alt &&
        key.wVirtualKeyCode == 'Z') {
        if (text_.empty() && !overflowed_) {
            return {
                ConsoleEditStatus::EndOfInput,
                {}
            };
        }
        return {ConsoleEditStatus::Ignored, {}};
    }
    if (key.wVirtualKeyCode == VK_ESCAPE) {
        reset();
        return {
            ConsoleEditStatus::Cancelled,
            {}
        };
    }
    if (key.wVirtualKeyCode == VK_RETURN) {
        if (enterHeld_) {
            return {ConsoleEditStatus::Ignored, {}};
        }
        enterHeld_ = true;
        if (overflowed_) {
            text_.clear();
            overflowed_ = false;
            return {
                ConsoleEditStatus::TooLong,
                {}
            };
        }
        auto result = std::move(text_);
        text_.clear();
        return {
            ConsoleEditStatus::Line,
            std::move(result)
        };
    }
    if (key.wVirtualKeyCode == VK_BACK) {
        if (overflowed_) {
            return {ConsoleEditStatus::Pending, {}};
        }
        for (WORD i = 0;
             i < key.wRepeatCount &&
             !text_.empty();
             ++i) {
            const wchar_t last = text_.back();
            text_.pop_back();
            if (lowSurrogate(last) &&
                !text_.empty() &&
                highSurrogate(text_.back())) {
                text_.pop_back();
            }
        }
        return {ConsoleEditStatus::Pending, {}};
    }
    if (ctrl && !alt) {
        return {ConsoleEditStatus::Ignored, {}};
    }
    const wchar_t c = key.uChar.UnicodeChar;
    if (c < 32 || c == 127) {
        return {ConsoleEditStatus::Ignored, {}};
    }
    if (overflowed_) {
        return {ConsoleEditStatus::Pending, {}};
    }
    for (WORD i = 0;
         i < key.wRepeatCount;
         ++i) {
        if (text_.size() >= MaxUnits) {
            overflowed_ = true;
            break;
        }
        text_.push_back(c);
    }
    return {ConsoleEditStatus::Pending, {}};
}
void ConsoleLineEditor::reset() noexcept {
    text_.clear();
    overflowed_ = false;
    // Enter permanece protegido ate a libertacao.
}
const std::wstring&
ConsoleLineEditor::text() const noexcept {
    return text_;
}
bool ConsoleLineEditor::overflowed() const noexcept {
    return overflowed_;
}
}