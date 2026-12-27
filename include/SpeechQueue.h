#pragma once
#include <deque>
#include <optional>
#include <string>
#include <utility>
#include <cstddef>
namespace quiz {
struct SpeechMessage { std::string context; std::string text; bool repeat=false; };
class SpeechQueue {
 std::deque<SpeechMessage> queue_;
public:
 static constexpr std::size_t capacity=64;
 static constexpr std::size_t maxBytes=16384;
 bool push(SpeechMessage message) {
  if(queue_.size()>=capacity || message.context.empty() || message.context.size()>256 || message.text.empty() || message.text.size()>maxBytes || message.text.find('\0')!=std::string::npos || message.context.find('\0')!=std::string::npos) return false;
  queue_.push_back(std::move(message)); return true;
 }
 std::optional<SpeechMessage> pop() {
  if(queue_.empty()) return std::nullopt;
  auto message=std::move(queue_.front()); queue_.pop_front(); return message;
 }
 std::size_t size() const noexcept {return queue_.size();}
 void clear() noexcept {queue_.clear();}
};
}