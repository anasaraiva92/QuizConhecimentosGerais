#ifndef QUIZ_INPUT_SELECTOR_H
#define QUIZ_INPUT_SELECTOR_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
namespace quiz {
enum class InputKind {
    Console,
    Pipe,
    DiskFile,
    Missing,
    Invalid,
    Unsupported
};
struct InputSelection {
    InputKind kind;
    DWORD error = ERROR_SUCCESS;
    bool supportsTimedInput() const noexcept;
};
class InputSelector {
public:
    static InputSelection detect(
        HANDLE input
    ) noexcept;
    static InputSelection detectStandardInput() noexcept;
};
}
#endif