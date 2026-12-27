#pragma once
#include <windows.h>
#include <filesystem>
#include <string_view>
namespace quiz {
class NvdaClient {
public:
    NvdaClient() noexcept = default;
    ~NvdaClient() noexcept;
    NvdaClient(const NvdaClient&) = delete;
    NvdaClient& operator=(const NvdaClient&) = delete;
    bool load(const std::filesystem::path& trustedPath) noexcept;
    void unload() noexcept;
    DWORD testRunning() const noexcept;
    DWORD speakText(std::string_view text) const;
    bool loaded() const noexcept { return module_ != nullptr; }
    bool supportsIsSpeaking() const noexcept { return speaking_ != nullptr; }
    DWORD lastError() const noexcept { return error_; }
private:
    using NoArg = unsigned long (WINAPI*)();
    using Speak = unsigned long (WINAPI*)(const wchar_t*);
    using Speaking = unsigned long (WINAPI*)(unsigned char*);
    HMODULE module_ = nullptr;
    NoArg running_ = nullptr, cancel_ = nullptr;
    Speak speak_ = nullptr;
    Speaking speaking_ = nullptr;
    DWORD error_ = ERROR_SUCCESS;
};
}