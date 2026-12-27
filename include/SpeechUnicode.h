#pragma once
#include <optional>
#include <string>
#include <string_view>
namespace quiz {
std::optional<std::wstring> speechUnicode(std::string_view text);
}