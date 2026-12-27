#include "InputSelector.h"
namespace quiz {
bool InputSelection::supportsTimedInput() const noexcept {
    return kind == InputKind::Console ||
           kind == InputKind::Pipe;
}
InputSelection InputSelector::detect(
    HANDLE input
) noexcept {
    if (input == nullptr) {
        return {
            InputKind::Missing,
            ERROR_INVALID_HANDLE
        };
    }
    if (input == INVALID_HANDLE_VALUE) {
        return {
            InputKind::Invalid,
            ERROR_INVALID_HANDLE
        };
    }
    SetLastError(ERROR_SUCCESS);
    const DWORD type = GetFileType(input);
    const DWORD typeError = GetLastError();
    if (type == FILE_TYPE_UNKNOWN) {
        if (typeError != ERROR_SUCCESS) {
            return {
                InputKind::Invalid,
                typeError
            };
        }
        return {
            InputKind::Unsupported,
            ERROR_NOT_SUPPORTED
        };
    }
    if (type == FILE_TYPE_CHAR) {
        DWORD mode = 0;
        DWORD events = 0;
        if (GetConsoleMode(input, &mode) &&
            GetNumberOfConsoleInputEvents(input, &events)) {
            return {
                InputKind::Console,
                ERROR_SUCCESS
            };
        }
        return {
            InputKind::Unsupported,
            ERROR_NOT_SUPPORTED
        };
    }
    if (type == FILE_TYPE_PIPE) {
        DWORD flags = 0;
        if (!GetNamedPipeInfo(
                input,
                &flags,
                nullptr,
                nullptr,
                nullptr)) {
            return {
                InputKind::Unsupported,
                GetLastError()
            };
        }
        if ((flags & PIPE_TYPE_MESSAGE) != 0) {
            return {
                InputKind::Unsupported,
                ERROR_NOT_SUPPORTED
            };
        }
        DWORD available = 0;
        if (!PeekNamedPipe(
                input,
                nullptr,
                0,
                nullptr,
                &available,
                nullptr)) {
            const DWORD error = GetLastError();
            if (error != ERROR_BROKEN_PIPE &&
                error != ERROR_HANDLE_EOF) {
                return {
                    InputKind::Unsupported,
                    error
                };
            }
        }
        return {
            InputKind::Pipe,
            ERROR_SUCCESS
        };
    }
    if (type == FILE_TYPE_DISK) {
        return {
            InputKind::DiskFile,
            ERROR_SUCCESS
        };
    }
    return {
        InputKind::Unsupported,
        ERROR_NOT_SUPPORTED
    };
}
InputSelection InputSelector::detectStandardInput() noexcept {
    SetLastError(ERROR_SUCCESS);
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    if (input == INVALID_HANDLE_VALUE) {
        return {
            InputKind::Invalid,
            GetLastError()
        };
    }
    return detect(input);
}
}