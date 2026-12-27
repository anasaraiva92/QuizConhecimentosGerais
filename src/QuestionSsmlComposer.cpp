#include "QuestionSsmlComposer.hpp"
#include <cctype>
#include <stdexcept>
namespace quiz {
namespace accessibility {
namespace {
bool hasContent(const std::string& text) {
    for (unsigned char ch : text) {
        if (!std::isspace(ch)) {
            return true;
        }
    }
    return false;
}
bool validControls(const std::string& text) {
    for (unsigned char ch : text) {
        if (ch < 32 && ch != 9 && ch != 10 && ch != 13) {
            return false;
        }
    }
    return true;
}
std::string sentence(std::string text) {
    while (!text.empty() &&
           std::isspace(static_cast<unsigned char>(text.back()))) {
        text.pop_back();
    }
    if (text.empty()) {
        return text;
    }
    const char last = text.back();
    if (last != '.' && last != '?' && last != '!') {
        text += '.';
    }
    return text;
}
void appendSentence(std::string& result, const std::string& text) {
    if (!result.empty()) {
        result += ' ';
    }
    result += sentence(text);
}
}
bool QuestionSsmlComposer::validate(
    const QuestionSpeechData& data
) {
    if (data.number < 1 ||
        data.total < 1 ||
        data.number > data.total ||
        data.seconds < 1) {
        return false;
    }
    if (!hasContent(data.category) ||
        !hasContent(data.level) ||
        !hasContent(data.question)) {
        return false;
    }
    if (!validControls(data.category) ||
        !validControls(data.level) ||
        !validControls(data.question)) {
        return false;
    }
    for (const auto& option : data.options) {
        if (!hasContent(option) ||
            !validControls(option)) {
            return false;
        }
    }
    return true;
}
std::string QuestionSsmlComposer::escapeXml(
    const std::string& text
) {
    std::string result;
    for (char ch : text) {
        switch (ch) {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&apos;"; break;
            default: result += ch; break;
        }
    }
    return result;
}
std::string QuestionSsmlComposer::composeText(
    const QuestionSpeechData& data
) {
    if (!validate(data)) {
        throw std::invalid_argument("Invalid question speech data");
    }
    std::string result;
    appendSentence(
        result,
        u8"Pergunta número " +
        std::to_string(data.number) +
        " de " +
        std::to_string(data.total)
    );
    appendSentence(result, "Categoria: " + data.category);
    appendSentence(result, u8"Nível: " + data.level);
    appendSentence(result, data.question);
    const std::array<char, 4> letters = {'A', 'B', 'C', 'D'};
    for (std::size_t i = 0; i < data.options.size(); ++i) {
        std::string label = u8"Opção ";
        label += letters[i];
        label += ". ";
        label += data.options[i];
        appendSentence(result, label);
    }
    if (data.allowRepeat) {
        appendSentence(
            result,
            "Para repetir a pergunta, prima a tecla R, "
            "seguida da tecla Enter."
        );
    }
    if (data.requireConfirmation) {
        appendSentence(
            result,
            "Quando estiver preparado, prima Enter."
        );
    }
    if (data.seconds == 20) {
        appendSentence(
            result,
            u8"Terá vinte segundos para responder."
        );
    } else if (data.seconds == 1) {
        appendSentence(
            result,
            u8"Terá um segundo para responder."
        );
    } else {
        appendSentence(
            result,
            u8"Terá " +
            std::to_string(data.seconds) +
            " segundos para responder."
        );
    }
    return result;
}
std::string QuestionSsmlComposer::composeSsml(
    const QuestionSpeechData& data
) {
    return
        "<speak><mark name=\"quiz_start\" />" +
        escapeXml(composeText(data)) +
        "<mark name=\"quiz_end\" /></speak>";
}
}
}