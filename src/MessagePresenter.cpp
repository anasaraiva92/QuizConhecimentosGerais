#include "MessagePresenter.h"
namespace quiz {
MessagePresenter::MessagePresenter(std::ostream& output, std::ostream& errors) noexcept : output_(output), errors_(errors) {}
std::string MessagePresenter::format(const Message& message) {
    std::string text;
    for (std::size_t i = 0; i < message.lines.size(); ++i) {
        text += message.lines[i];
        if (!message.prompt || i + 1 < message.lines.size()) text += '\n';
    }
    return text;
}
bool MessagePresenter::present(const Message& message) {
    auto& stream = message.kind == MessageKind::Error ? errors_ : output_;
    const auto text = format(message);
    stream.write(text.data(), static_cast<std::streamsize>(text.size()));
    stream.flush();
    return static_cast<bool>(stream);
}
}