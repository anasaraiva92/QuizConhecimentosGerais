#ifndef QUIZ_QUESTION_SPEECH_WORKER_HPP
#define QUIZ_QUESTION_SPEECH_WORKER_HPP
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
namespace quiz {
namespace accessibility {
enum class SpeechWorkerStatus {
    Completed = 0,
    SpeechFailed = 1,
    LaunchFailed = 2,
    Timeout = 3,
    WorkerExited = 4,
    InvalidResult = 5,
    WaitFailed = 6,
    PreparationFailed = 7
};
struct SpeechWorkerResult {
    bool completed = false;
    unsigned long connectionCode = ERROR_GEN_FAILURE;
    unsigned long speechCode = ERROR_GEN_FAILURE;
    unsigned startMarks = 0;
    unsigned endMarks = 0;
    unsigned unexpectedMarks = 0;
    DWORD workerExitCode = 0;
    SpeechWorkerStatus status =
        SpeechWorkerStatus::LaunchFailed;
};
class SpeechWorkerHandle {
public:
    explicit SpeechWorkerHandle(HANDLE value)
        : value_(value) {
    }
    ~SpeechWorkerHandle() {
        if (
            value_ &&
            value_ != INVALID_HANDLE_VALUE
        ) {
            CloseHandle(value_);
        }
    }
    SpeechWorkerHandle(
        const SpeechWorkerHandle&
    ) = delete;
    SpeechWorkerHandle& operator=(
        const SpeechWorkerHandle&
    ) = delete;
    HANDLE get() const {
        return value_;
    }
private:
    HANDLE value_;
};
inline SpeechWorkerResult runSpeechWorker(
    const std::filesystem::path& worker,
    const std::filesystem::path& dll,
    const std::filesystem::path& sample,
    const std::filesystem::path& resultPath,
    DWORD timeoutMs = 90000
) {
    SpeechWorkerResult result;
    if (
        !worker.is_absolute() ||
        !dll.is_absolute() ||
        !sample.is_absolute() ||
        !resultPath.is_absolute() ||
        timeoutMs == 0
    ) {
        result.status =
            SpeechWorkerStatus::PreparationFailed;
        return result;
    }
    std::error_code error;
    std::filesystem::remove(
        resultPath,
        error
    );
    if (error) {
        result.status =
            SpeechWorkerStatus::PreparationFailed;
        return result;
    }
    std::wstring command =
        L"\"" + worker.wstring() +
        L"\" \"" + dll.wstring() +
        L"\" \"" + sample.wstring() +
        L"\" \"" + resultPath.wstring() +
        L"\"";
    const auto workingDirectory =
        worker.parent_path();
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const BOOL created = CreateProcessW(
        worker.c_str(),
        command.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        workingDirectory.c_str(),
        &startup,
        &process
    );
    if (!created) {
        result.status =
            SpeechWorkerStatus::LaunchFailed;
        result.workerExitCode =
            GetLastError();
        return result;
    }
    SpeechWorkerHandle processHandle(
        process.hProcess
    );
    SpeechWorkerHandle threadHandle(
        process.hThread
    );
    const DWORD waited = WaitForSingleObject(
        processHandle.get(),
        timeoutMs
    );
    if (waited == WAIT_TIMEOUT) {
        TerminateProcess(
            processHandle.get(),
            ERROR_TIMEOUT
        );
        WaitForSingleObject(
            processHandle.get(),
            5000
        );
        result.status =
            SpeechWorkerStatus::Timeout;
        result.workerExitCode = ERROR_TIMEOUT;
        return result;
    }
    if (waited != WAIT_OBJECT_0) {
        result.workerExitCode = GetLastError();
        TerminateProcess(
            processHandle.get(),
            ERROR_PROCESS_ABORTED
        );
        WaitForSingleObject(
            processHandle.get(),
            5000
        );
        result.status =
            SpeechWorkerStatus::WaitFailed;
        return result;
    }
    DWORD exitCode = 0;
    if (
        !GetExitCodeProcess(
            processHandle.get(),
            &exitCode
        )
    ) {
        result.status =
            SpeechWorkerStatus::WaitFailed;
        result.workerExitCode = GetLastError();
        return result;
    }
    result.workerExitCode = exitCode;
    if (exitCode != 0) {
        result.status =
            SpeechWorkerStatus::WorkerExited;
        return result;
    }
    std::ifstream input(resultPath);
    std::string magic;
    int completed = -1;
    if (
        !(input
            >> magic
            >> completed
            >> result.connectionCode
            >> result.speechCode
            >> result.startMarks
            >> result.endMarks
            >> result.unexpectedMarks) ||
        magic != "QUIZ_WORKER_V1" ||
        (completed != 0 && completed != 1)
    ) {
        result.status =
            SpeechWorkerStatus::InvalidResult;
        return result;
    }
    std::string extra;
    if (input >> extra) {
        result.status =
            SpeechWorkerStatus::InvalidResult;
        return result;
    }
    const bool correct =
        result.connectionCode == ERROR_SUCCESS &&
        result.speechCode == ERROR_SUCCESS &&
        result.startMarks == 1 &&
        result.endMarks == 1 &&
        result.unexpectedMarks == 0;
    result.completed =
        completed == 1 && correct;
    if (completed == 1 && !correct) {
        result.status =
            SpeechWorkerStatus::InvalidResult;
        return result;
    }
    result.status =
        result.completed
            ? SpeechWorkerStatus::Completed
            : SpeechWorkerStatus::SpeechFailed;
    return result;
}
}
}
#endif