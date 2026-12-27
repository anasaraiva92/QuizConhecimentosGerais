#include "SpeechUnicode.h"
#include <windows.h>
namespace quiz {
std::optional<std::wstring> speechUnicode(std::string_view text) {
    if(text.empty() || text.size()>16384 || text.find('\0')!=std::string_view::npos) return std::nullopt;
    const int size=static_cast<int>(text.size());
    const int units=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),size,nullptr,0);
    if(units<=0 || units>4096) return std::nullopt;
    std::wstring result(static_cast<std::size_t>(units),L'\0');
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),size,result.data(),units)!=units) return std::nullopt;
    return result;
}
}