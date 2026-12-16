// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp17/tests/13-string-view/0.cpp
// Exercise/练习: cpp17 | 13-string-view | 借用字符串 - string_view
// Tips/提示: 返回不分配的切片，并在修改之前保存独立副本。
// Docs/文档: https://en.cppreference.com/w/cpp/string/basic_string_view
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/13-string-view.md
// Auto-Checker/自动检测命令: d2x checker cpp17-13-string-view-0

// 1. 返回不分配的切片，并在修改之前保存独立副本。
import std;
import d2x;

std::string_view key(std::string_view line) {
    return line.D2X_YOUR_ANSWER(0, line.find('='));
}

bool run_case() {
    std::string row = "mode=fast";
    auto view = key(row);
    std::string saved(D2X_YOUR_ANSWER);
    row.front() = 'M';
    return view == "Mode" && saved == "mode"
        && key("bare") == "bare" && key("=v").empty()
        && key(std::string_view("a\0b=x", 5)).size() == 3;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
