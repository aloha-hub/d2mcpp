// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/13-string-view/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

std::string_view key(std::string_view line) {
    return line.substr(0, line.find('='));
}

bool run_case() {
    std::string row = "mode=fast";
    auto view = key(row);
    std::string saved(view);
    row.front() = 'M';
    return view == "Mode" && saved == "mode"
        && key("bare") == "bare" && key("=v").empty()
        && key(std::string_view("a\0b=x", 5)).size() == 3;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
