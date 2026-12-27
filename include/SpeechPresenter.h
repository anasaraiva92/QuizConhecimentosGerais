#pragma once
#include "MessagePresenter.h"
#include <functional>
#include <string_view>
#include <windows.h>
namespace quiz {
struct PresentationResult { bool console; bool attempted; DWORD speechStatus; };
class SpeechPresenter {
 MessagePresenter& console_;
 std::function<DWORD(std::string_view)> speech_;
public:
 SpeechPresenter(MessagePresenter& console, std::function<DWORD(std::string_view)> speech):console_(console),speech_(speech){}
 PresentationResult present(const Message& message,bool enabled);
};
}