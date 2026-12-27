#include "NvdaClient.h"
#include "SpeechUnicode.h"
#include <cstring>
namespace quiz {
namespace {
template<class T> T symbol(HMODULE m, const char* name) noexcept {
    FARPROC raw = GetProcAddress(m, name);
    T result = nullptr;
    static_assert(sizeof(result) == sizeof(raw));
    std::memcpy(&result, &raw, sizeof(result));
    return result;
}
}
DWORD NvdaClient::testRunning() const noexcept { return running_ ? running_() : ERROR_INVALID_HANDLE; }
namespace {
bool interactiveDesktop() noexcept {
    HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);
    if(!input) return false;
    wchar_t name[256]={}; DWORD needed=0;
    const bool ok=GetUserObjectInformationW(input,UOI_NAME,name,sizeof(name),&needed)!=FALSE;
    CloseDesktop(input);
    HDESK current=GetThreadDesktop(GetCurrentThreadId());
    wchar_t own[256]={};
    return ok && current && GetUserObjectInformationW(current,UOI_NAME,own,sizeof(own),&needed) &&
        lstrcmpiW(name,L"Default")==0 && lstrcmpiW(own,L"Default")==0;
}
}
DWORD NvdaClient::speakText(std::string_view text) const {
    if(!speak_) return ERROR_INVALID_HANDLE;
    const auto wide=speechUnicode(text);
    if(!wide) return ERROR_INVALID_DATA;
    if(!interactiveDesktop()) return ERROR_ACCESS_DENIED;
    const DWORD status=testRunning();
    if(status!=ERROR_SUCCESS) return status;
    if(!interactiveDesktop()) return ERROR_ACCESS_DENIED;
    return speak_(wide->c_str());
}
NvdaClient::~NvdaClient() noexcept { unload(); }
void NvdaClient::unload() noexcept {
    running_ = nullptr; cancel_ = nullptr; speak_ = nullptr; speaking_ = nullptr;
    if (module_) { FreeLibrary(module_); module_ = nullptr; }
}
bool NvdaClient::load(const std::filesystem::path& path) noexcept {
    if (loaded()) { error_ = ERROR_ALREADY_EXISTS; return false; }
    if (!path.is_absolute()) { error_ = ERROR_INVALID_PARAMETER; return false; }
    module_ = LoadLibraryExW(path.c_str(), nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module_) { error_ = GetLastError(); return false; }
    running_ = symbol<NoArg>(module_, "nvdaController_testIfRunning");
    cancel_ = symbol<NoArg>(module_, "nvdaController_cancelSpeech");
    speak_ = symbol<Speak>(module_, "nvdaController_speakText");
    speaking_ = symbol<Speaking>(module_, "nvdaController_isSpeaking");
    if (!running_ || !cancel_ || !speak_) {
        unload(); error_ = ERROR_PROC_NOT_FOUND; return false;
    }
    error_ = ERROR_SUCCESS; return true;
}
}