#ifndef QUESTION_SSML_COMPOSER_HPP
#define QUESTION_SSML_COMPOSER_HPP
#include <array>
#include <string>
namespace quiz {
namespace accessibility {
struct QuestionSpeechData {
    int number = 1;
    int total = 1;
    int seconds = 20;
    std::string category;
    std::string level;
    std::string question;
    std::array<std::string, 4> options;
    bool allowRepeat = true;
    bool requireConfirmation = true;
};
class QuestionSsmlComposer {
public:
    static bool validate(const QuestionSpeechData& data);
    static std::string escapeXml(const std::string& text);
    static std::string composeText(const QuestionSpeechData& data);
    static std::string composeSsml(const QuestionSpeechData& data);
};
}
}
#endif