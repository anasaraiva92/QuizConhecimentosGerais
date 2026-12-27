#include "QuestionSpeechNormalizer.hpp"
#include <cstdint>
#include <regex>
#include <stdexcept>
#include <utility>
#include <vector>
namespace quiz {
namespace accessibility {
namespace {
void replaceAll(
    std::string& text,
    const std::string& from,
    const std::string& to
) {
    std::size_t position = 0;
    while ((position = text.find(from, position))
           != std::string::npos) {
        text.replace(position, from.size(), to);
        position += to.size();
    }
}
std::string collapseWhitespace(std::string text) {
    text = std::regex_replace(
        text,
        std::regex("\\s+"),
        " "
    );
    const auto first = text.find_first_not_of(' ');
    if (first == std::string::npos) {
        return "";
    }
    const auto last = text.find_last_not_of(' ');
    return text.substr(first, last - first + 1);
}
}
bool QuestionSpeechNormalizer::isValidXmlUtf8(
    const std::string& text
) {
    std::size_t i = 0;
    while (i < text.size()) {
        const auto first =
            static_cast<unsigned char>(text[i]);
        std::uint32_t code = 0;
        std::uint32_t minimum = 0;
        std::size_t length = 0;
        if (first <= 0x7F) {
            code = first;
            length = 1;
        } else if (first >= 0xC2 && first <= 0xDF) {
            code = first & 0x1F;
            length = 2;
            minimum = 0x80;
        } else if (first >= 0xE0 && first <= 0xEF) {
            code = first & 0x0F;
            length = 3;
            minimum = 0x800;
        } else if (first >= 0xF0 && first <= 0xF4) {
            code = first & 0x07;
            length = 4;
            minimum = 0x10000;
        } else {
            return false;
        }
        if (i + length > text.size()) {
            return false;
        }
        for (std::size_t j = 1; j < length; ++j) {
            const auto next =
                static_cast<unsigned char>(text[i + j]);
            if ((next & 0xC0) != 0x80) {
                return false;
            }
            code = (code << 6) | (next & 0x3F);
        }
        if (code < minimum ||
            code > 0x10FFFF ||
            (code >= 0xD800 && code <= 0xDFFF)) {
            return false;
        }
        const bool validXml =
            code == 0x09 ||
            code == 0x0A ||
            code == 0x0D ||
            (code >= 0x20 && code <= 0xD7FF) ||
            (code >= 0xE000 && code <= 0xFFFD) ||
            (code >= 0x10000 && code <= 0x10FFFF);
        if (!validXml) {
            return false;
        }
        i += length;
    }
    return true;
}
std::string QuestionSpeechNormalizer::normalize(
    const std::string& text,
    const std::string& category
) {
    if (!isValidXmlUtf8(text)) {
        throw std::invalid_argument(
            "Invalid UTF-8 or XML character"
        );
    }
    std::string result = text;
    if (category == "informatica") {
        replaceAll(result, "C++", "C mais mais");
        result = std::regex_replace(
            result,
            std::regex(
                "(^|[^A-Za-z0-9_])\\.(docx|doc|exe|jpg|mp3|txt)\\b",
                std::regex_constants::icase
            ),
            "$1ponto $2"
        );
    }
    if (category == "matematica") {
        const std::vector<
            std::pair<std::string,std::string>
        > replacements = {
            {u8"πr²", "pi vezes o raio ao quadrado"},
            {u8"2πr", "dois vezes pi vezes o raio"},
            {u8"πd", u8"pi vezes o diâmetro"},
            {u8"r²", "raio ao quadrado"},
            {u8"²", " ao quadrado"},
            {u8"³", " ao cubo"},
            {u8"⁵", " elevado a cinco"},
            {u8"√", "raiz quadrada de "},
            {u8"π", "pi"},
            {"%", " por cento"},
            {u8"°", " graus"}
        };
        for (const auto& item : replacements) {
            replaceAll(result, item.first, item.second);
        }
        result = std::regex_replace(
            result,
            std::regex("([0-9])\\s*x\\s*(?=[0-9])"),
            "$1 multiplicado por "
        );
        result = std::regex_replace(
            result,
            std::regex("([0-9])\\s*\\+\\s*(?=[0-9])"),
            "$1 mais "
        );
        result = std::regex_replace(
            result,
            std::regex("([0-9])\\s*-\\s*(?=[0-9])"),
            "$1 menos "
        );
    }
    if (category == "ciencias") {
        replaceAll(
            result,
            "km/s",
            u8" quilómetros por segundo"
        );
        replaceAll(
            result,
            u8"m/s²",
            " metros por segundo ao quadrado"
        );
        const std::vector<
            std::pair<std::string,std::string>
        > formulas = {
            {"H2O", "H dois O"},
            {"CO2", "C O dois"},
            {"O2", "O dois"},
            {"C2O", "C dois O"},
            {"CO", "C O"},
            {"NaCl", "N A C L"},
            {"B12", "B doze"}
        };
        for (const auto& item : formulas) {
            result = std::regex_replace(
                result,
                std::regex("\\b" + item.first + "\\b"),
                item.second
            );
        }
    }
    result = collapseWhitespace(result);
    if (!isValidXmlUtf8(result)) {
        throw std::invalid_argument(
            "Invalid normalized text"
        );
    }
    return result;
}
}
}