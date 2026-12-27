#ifndef QUIZ_CONSOLE_LINE_EDITOR_H
#define QUIZ_CONSOLE_LINE_EDITOR_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <cstddef>
namespace quiz {
enum class ConsoleEditStatus {
    Pending,
    Line,
    Cancelled,
    EndOfInput,
    TooLong,
    Ignored
};
struct ConsoleEditResult {
    ConsoleEditStatus status;
    std::wstring text;
};
class ConsoleLineEditor {
public:
    static constexpr std::size_t MaxUnits = 256;
    ConsoleEditResult process(
        const INPUT_RECORD& event
    );
    void reset() noexcept;
    const std::wstring& text() const noexcept;
    bool overflowed() const noexcept;
private:
    std::wstring text_;
    bool overflowed_ = false;
    bool enterHeld_ = false;
};
}
#endif