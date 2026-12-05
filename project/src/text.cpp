#include "text.h"
#include <algorithm>
#include <ranges>
#include <cctype>

namespace nano_edr {
namespace {
char ToLowerAscii(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}
bool SameNoCase(char left, char right) {
    return ToLowerAscii(left) == ToLowerAscii(right);
}
}  // namespace
bool EqualsIgnoreCase(const std::string& a, const std::string& b) {
    return std::ranges::equal(a, b, SameNoCase);
}
bool ContainsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) return true;
    auto match = std::ranges::search(haystack, needle, SameNoCase);
    return !match.empty();
}
bool EndsWithIgnoreCase(const std::string& str, const std::string& suffix) {
    if (suffix.size() > str.size()) return false;
    return std::equal(suffix.rbegin(), suffix.rend(), str.rbegin(), SameNoCase);
}
}