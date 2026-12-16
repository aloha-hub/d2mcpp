// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/13-policy-based-design/0.cpp
// Exercise/练习: templates | 13-policy-based-design | Policy-Based Design
// Tips/提示: Choose the default and reverse comparators, then invoke the stored policy with the candidate first.
// Docs/文档: https://en.cppreference.com/w/cpp/container/priority_queue
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/13-policy-based-design.md
// Auto-Checker/自动检测命令: d2x checker templates-13-policy-based-design-0

// 1. Choose the default and reverse comparators, then invoke the stored policy with the candidate first.
import std;
import d2x;

template<class Prefer = D2X_YOUR_ANSWER>
struct Best {
    int value;
    Prefer prefer;
    explicit Best(int seed, Prefer p = Prefer{}) : value(seed), prefer(p) {}
    void offer(int candidate) {
        if (D2X_YOUR_ANSWER) value = candidate;
    }
};

struct ByRemainder {
    int divisor;
    bool operator()(int a, int b) const {
        return a % divisor < b % divisor;
    }
};

bool run_case() {
    Best<> low(8);
    Best<D2X_YOUR_ANSWER> high(8);
    Best<ByRemainder> custom(8, ByRemainder{5});
    for (int x : {2, 11, 6}) {
        low.offer(x);
        high.offer(x);
        custom.offer(x);
    }
    return low.value == 2 && high.value == 11 && custom.value == 11;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
