// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/15-apply-invoke/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Total {
    int sum = 0;
    int add(int x) { return sum += x; }
};

bool run_case() {
    Total t;
    auto args = std::make_tuple(std::ref(t), 5);
    int result = std::apply(&Total::add, args);
    auto& field = std::invoke(&Total::sum, t);
    ++field;
    return result == 5 && t.sum == 6 && &field == &t.sum;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
