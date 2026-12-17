// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/13-string-view/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

std::optional<unsigned> parse_port(std::string_view text) {
    if (text.empty()) return std::nullopt;
    unsigned port = 0;
    const char* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, port);
    if (result.ec != std::errc{} || result.ptr != end)
        return std::nullopt;
    if (port == 0 || port > 65535) return std::nullopt;
    return port;
}

bool run_case() {
    std::string_view record = "8080,443";
    return parse_port(record.substr(0, 4)) == 8080
        && parse_port("1") == 1 && parse_port("65535") == 65535
        && !parse_port(record) && !parse_port(" 80")
        && !parse_port("0") && !parse_port("65536")
        && !parse_port("999999999999999999999999999999")
        && !parse_port(std::string_view("8\0x", 3))
        && !parse_port({});
}

int main() {
    d2x::check(run_case(), "accept only complete decimal port fields from 1 to 65535");
    return 0;
}
