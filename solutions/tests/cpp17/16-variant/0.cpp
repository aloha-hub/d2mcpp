// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/16-variant/0.cpp
// CI and maintainers only. Start with the exercise above.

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
    std::visit(Execute{total}, cmd);
    if (total != 7 || !std::holds_alternative<Add>(cmd)) return false;
    cmd = Clear{};
    std::visit(Execute{total}, cmd);
    return total == 0 && std::get_if<Add>(&cmd) == nullptr;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
