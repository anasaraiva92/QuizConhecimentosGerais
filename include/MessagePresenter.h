#ifndef QUIZ_MESSAGE_PRESENTER_H
#define QUIZ_MESSAGE_PRESENTER_H
#include <ostream>
#include <string>
#include <vector>
namespace quiz {
enum class MessageKind { Menu, Question, Result, Score, Warning, Error, Prompt, Information };
struct Message { MessageKind kind; std::vector<std::string> lines; bool prompt = false; };
class MessagePresenter {
public:
    MessagePresenter(std::ostream& output, std::ostream& errors) noexcept;
    bool present(const Message& message);
    static std::string format(const Message& message);
private:
    std::ostream& output_;
    std::ostream& errors_;
};
}
#endif