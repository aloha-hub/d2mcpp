// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp17/tests/16-variant/0.cpp
// Exercise/练习: cpp17 | 16-variant | Typed messages with variant and visit
// Tips/提示: Dispatch a command and verify the active alternative.
// Docs/文档: https://en.cppreference.com/w/cpp/utility/variant
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/16-variant.md
// Auto-Checker/自动检测命令: d2x checker cpp17-16-variant-0

// 1. Dispatch a command and verify the active alternative.
import std;
import d2x;

struct Add { int amount; };
struct Clear {};
using Command = std::variant<Add, Clear>;

struct Execute {
    int& total;
    void operator()(Add a) const { total += a.amount; }
    void operator()(Clear) const { total = 0; }
};

bool run_case() {
    int total = 4;
    Command cmd = Add{3};
    std::D2X_YOUR_ANSWER(Execute{total}, cmd);
    if (total != 7 || !std::D2X_YOUR_ANSWER(cmd)) return false;
    cmd = Clear{};
    std::visit(Execute{total}, cmd);
    return total == 0 && std::get_if<Add>(&cmd) == nullptr;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
