// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp17/tests/13-string-view/1.cpp
// Exercise/练习: cpp17 | 13-string-view | 零拷贝解析端口号
// Tips/提示: 只解析视图覆盖的字节，拒绝尾随字符、空输入、数值溢出和越界端口。
// Docs/文档: https://en.cppreference.com/w/cpp/utility/from_chars
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/13-string-view.md
// Auto-Checker/自动检测命令: d2x checker cpp17-13-string-view-1

// 1. 只解析视图覆盖的字节，拒绝尾随字符、空输入、数值溢出和越界端口。
import std;
import d2x;

std::optional<unsigned> parse_port(std::string_view text) {
    if (text.empty()) return std::nullopt;
    unsigned port = 0;
    const char* end = D2X_YOUR_ANSWER;
    auto result = std::from_chars(text.data(), end, port);
    if (result.ec != std::errc{} || D2X_YOUR_ANSWER)
        return std::nullopt;
    if (D2X_YOUR_ANSWER) return std::nullopt;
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
    d2x::wait(); // 2. 通过检查后删除本行。
    return 0;
}
