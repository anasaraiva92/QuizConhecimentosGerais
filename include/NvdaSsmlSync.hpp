#ifndef NVDA_SSML_SYNC_HPP
#define NVDA_SSML_SYNC_HPP

#include <windows.h>
#include <string>
#include <cstdint>

namespace quiz {
namespace accessibility {

struct NvdaSsmlResult {
    bool loaded = false;
    bool connected = false;
    bool executed = false;
    bool completed = false;

    std::uint32_t connectionCode = 0;
    std::uint32_t speechCode = 0;

    unsigned startMarks = 0;
    unsigned endMarks = 0;
    unsigned unexpectedMarks = 0;

    long long durationMs = 0;

    std::string error;
};

class NvdaSsmlSync {
public:
    static bool utf8ToWide(
        const std::string& input,
        std::wstring& output
    );

    static NvdaSsmlResult speak(
        const std::wstring& dllPath,
        const std::string& ssml
    );
};

}
}

#endif