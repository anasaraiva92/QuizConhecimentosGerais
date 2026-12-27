#include "UnifiedInputResult.h"
#include <limits>
#include <utility>
namespace quiz {
bool UnifiedInputResult::hasLine() const noexcept {
    return status == InputStatus::Line;
}
bool UnifiedInputResult::emptyLine() const noexcept {
    return hasLine() && text.empty();
}
static bool validUtf8(const std::string& text) {
    if (text.empty()) {
        return true;
    }
    if (text.find('\0') != std::string::npos ||
        text.size() >
        static_cast<std::size_t>(
            std::numeric_limits<int>::max())) {
        return false;
    }
    return MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        text.data(),
        static_cast<int>(text.size()),
        nullptr,
        0
    ) > 0;
}
static bool toUtf8(
    const std::wstring& text,
    std::string& output
) {
    output.clear();
    if (text.empty()) {
        return true;
    }
    if (text.find(L'\0') != std::wstring::npos ||
        text.size() >
        static_cast<std::size_t>(
            std::numeric_limits<int>::max())) {
        return false;
    }
    const int size = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        text.data(),
        static_cast<int>(text.size()),
        nullptr,
        0,
        nullptr,
        nullptr
    );
    if (size <= 0) {
        return false;
    }
    output.resize(static_cast<std::size_t>(size));
    const int written = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        text.data(),
        static_cast<int>(text.size()),
        output.data(),
        size,
        nullptr,
        nullptr
    );
    if (written != size) {
        output.clear();
        return false;
    }
    return true;
}
UnifiedInputResult unifyInput(
    const PipeReadResult& result
) {
    const auto source = InputSource::Redirected;
    InputStatus status = InputStatus::InputError;
    switch (result.status) {
    case PipeReadStatus::Line:
        if (!validUtf8(result.text)) {
            return {
                InputStatus::InvalidEncoding,
                source,
                {},
                ERROR_NO_UNICODE_TRANSLATION,
                result.endOfInputAfterLine
            };
        }
        return {
            InputStatus::Line,
            source,
            result.text,
            result.error,
            result.endOfInputAfterLine
        };
    case PipeReadStatus::Timeout:
        status = InputStatus::Timeout;
        break;
    case PipeReadStatus::EndOfInput:
        status = InputStatus::EndOfInput;
        break;
    case PipeReadStatus::InputError:
        status = InputStatus::InputError;
        break;
    case PipeReadStatus::UnsupportedInput:
        status = InputStatus::UnsupportedInput;
        break;
    case PipeReadStatus::TooLong:
        status = InputStatus::TooLong;
        break;
    case PipeReadStatus::InvalidTimer:
        status = InputStatus::InvalidTimer;
        break;
    }
    return {
        status,
        source,
        {},
        result.error,
        result.endOfInputAfterLine
    };
}
UnifiedInputResult unifyInput(
    const ConsoleReadResult& result
) {
    const auto source = InputSource::Console;
    InputStatus status = InputStatus::InputError;
    switch (result.status) {
    case ConsoleReadStatus::Line: {
        std::string text;
        if (!toUtf8(result.text, text)) {
            return {
                InputStatus::InvalidEncoding,
                source,
                {},
                ERROR_NO_UNICODE_TRANSLATION
            };
        }
        return {
            InputStatus::Line,
            source,
            std::move(text),
            result.error
        };
    }
    case ConsoleReadStatus::Timeout:
        status = InputStatus::Timeout;
        break;
    case ConsoleReadStatus::Cancelled:
        status = InputStatus::Cancelled;
        break;
    case ConsoleReadStatus::EndOfInput:
        status = InputStatus::EndOfInput;
        break;
    case ConsoleReadStatus::InputError:
        status = InputStatus::InputError;
        break;
    case ConsoleReadStatus::UnsupportedInput:
        status = InputStatus::UnsupportedInput;
        break;
    case ConsoleReadStatus::TooLong:
        status = InputStatus::TooLong;
        break;
    case ConsoleReadStatus::InvalidTimer:
        status = InputStatus::InvalidTimer;
        break;
    }
    return {status, source, {}, result.error};
}
}