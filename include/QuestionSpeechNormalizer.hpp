#ifndef QUESTION_SPEECH_NORMALIZER_HPP
#define QUESTION_SPEECH_NORMALIZER_HPP
#include <string>
namespace quiz {
namespace accessibility {
class QuestionSpeechNormalizer {
public:
    static bool isValidXmlUtf8(const std::string& text);
    static std::string normalize(
        const std::string& text,
        const std::string& category
    );
};
}
}
#endif