#include "NvdaSsmlSync.hpp"

#include <atomic>
#include <chrono>
#include <cwchar>
#include <limits>
#include <mutex>
#include <vector>

namespace {

using MarkCallback = DWORD (WINAPI*)(const wchar_t*);

using TestRunning = DWORD (WINAPI*)();

using SpeakSsml = DWORD (WINAPI*)(
    const wchar_t*,
    int,
    int,
    bool
);

using SetCallback = void (WINAPI*)(MarkCallback);

std::mutex speechMutex;

std::atomic<unsigned> startCount{0};
std::atomic<unsigned> endCount{0};
std::atomic<unsigned> unexpectedCount{0};

std::atomic<bool> sequenceValid{true};

DWORD WINAPI onMark(const wchar_t* name) {
    if (!name) {
        ++unexpectedCount;
        sequenceValid.store(false);
        return ERROR_SUCCESS;
    }

    if (std::wcscmp(name, L"quiz_start") == 0) {
        if (startCount.fetch_add(1) != 0 ||
            endCount.load() != 0) {
            sequenceValid.store(false);
        }
    }
    else if (std::wcscmp(name, L"quiz_end") == 0) {
        if (startCount.load() != 1 ||
            endCount.fetch_add(1) != 0) {
            sequenceValid.store(false);
        }
    }
    else {
        ++unexpectedCount;
        sequenceValid.store(false);
    }

    return ERROR_SUCCESS;
}

class LibraryGuard {
public:
    explicit LibraryGuard(HMODULE module)
        : module_(module) {}

    ~LibraryGuard() {
        if (module_) {
            FreeLibrary(module_);
        }
    }

    LibraryGuard(const LibraryGuard&) = delete;
    LibraryGuard& operator=(const LibraryGuard&) = delete;

private:
    HMODULE module_;
};

class CallbackGuard {
public:
    explicit CallbackGuard(SetCallback setter)
        : setter_(setter) {
        setter_(onMark);
    }

    ~CallbackGuard() {
        setter_(nullptr);
    }

    CallbackGuard(const CallbackGuard&) = delete;
    CallbackGuard& operator=(const CallbackGuard&) = delete;

private:
    SetCallback setter_;
};

template<typename T>
T loadFunction(HMODULE module, const char* name) {
    union {
        FARPROC raw;
        T typed;
    } function{};

    function.raw = GetProcAddress(module, name);
    return function.typed;
}

}

namespace quiz {
namespace accessibility {

bool NvdaSsmlSync::utf8ToWide(
    const std::string& input,
    std::wstring& output
) {
    output.clear();

    if (input.empty() ||
        input.find('\0') != std::string::npos ||
        input.size() >
            static_cast<std::size_t>(
                (std::numeric_limits<int>::max)()
            )) {
        return false;
    }

    const int size = static_cast<int>(input.size());

    const int required = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        input.data(),
        size,
        nullptr,
        0
    );

    if (required <= 0) {
        return false;
    }

    std::vector<wchar_t> buffer(
        static_cast<std::size_t>(required)
    );

    const int converted = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        input.data(),
        size,
        buffer.data(),
        required
    );

    if (converted != required) {
        return false;
    }

    output.assign(
        buffer.data(),
        static_cast<std::size_t>(converted)
    );

    return true;
}

NvdaSsmlResult NvdaSsmlSync::speak(
    const std::wstring& dllPath,
    const std::string& ssml
) {
    std::lock_guard<std::mutex> lock(speechMutex);

    NvdaSsmlResult result;

    std::wstring wide;

    if (!utf8ToWide(ssml, wide)) {
        result.error = "INVALID_UTF8_OR_EMPTY";
        return result;
    }

    if (dllPath.empty() ||
        dllPath.find(L'\0') != std::wstring::npos) {
        result.error = "INVALID_DLL_PATH";
        return result;
    }

    const bool absoluteDrive =
        dllPath.size() >= 3 &&
        dllPath[1] == L':' &&
        (dllPath[2] == L'\\' || dllPath[2] == L'/');

    const bool absoluteUnc =
        dllPath.size() >= 2 &&
        dllPath[0] == L'\\' &&
        dllPath[1] == L'\\';

    if (!absoluteDrive && !absoluteUnc) {
        result.error = "ABSOLUTE_DLL_PATH_REQUIRED";
        return result;
    }

    HMODULE module = LoadLibraryExW(
        dllPath.c_str(),
        nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
        LOAD_LIBRARY_SEARCH_SYSTEM32
    );

    if (!module) {
        result.error =
            "DLL_LOAD_FAILED_" +
            std::to_string(GetLastError());

        return result;
    }

    LibraryGuard library(module);

    result.loaded = true;

    const auto testRunning =
        loadFunction<TestRunning>(
            module,
            "nvdaController_testIfRunning"
        );

    const auto speakSsml =
        loadFunction<SpeakSsml>(
            module,
            "nvdaController_speakSsml"
        );

    const auto setCallback =
        loadFunction<SetCallback>(
            module,
            "nvdaController_setOnSsmlMarkReachedCallback"
        );

    if (!testRunning || !speakSsml || !setCallback) {
        result.error = "REQUIRED_EXPORT_MISSING";
        return result;
    }

    result.connectionCode = testRunning();

    if (result.connectionCode != ERROR_SUCCESS) {
        result.error = "NVDA_NOT_AVAILABLE";
        return result;
    }

    result.connected = true;

    startCount.store(0);
    endCount.store(0);
    unexpectedCount.store(0);
    sequenceValid.store(true);

    {
        CallbackGuard callback(setCallback);

        const auto started =
            std::chrono::steady_clock::now();

        result.executed = true;

        result.speechCode = speakSsml(
            wide.c_str(),
            -1,
            0,
            false
        );

        const auto finished =
            std::chrono::steady_clock::now();

        result.durationMs =
            std::chrono::duration_cast<
                std::chrono::milliseconds
            >(finished - started).count();

        result.startMarks = startCount.load();
        result.endMarks = endCount.load();
        result.unexpectedMarks = unexpectedCount.load();

        result.completed =
            result.speechCode == ERROR_SUCCESS &&
            result.startMarks == 1 &&
            result.endMarks == 1 &&
            result.unexpectedMarks == 0 &&
            sequenceValid.load();
    }

    if (result.speechCode != ERROR_SUCCESS) {
        result.error = "NVDA_SPEECH_FAILED";
    }
    else if (!result.completed) {
        result.error = "MARKERS_INCOMPLETE_OR_INVALID";
    }

    return result;
}

}
}