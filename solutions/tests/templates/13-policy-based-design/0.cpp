// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/13-policy-based-design/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class Prefer = std::less<int>>
struct Best {
    int value;
    Prefer prefer;
    explicit Best(int seed, Prefer p = Prefer{}) : value(seed), prefer(p) {}
    void offer(int candidate) {
        if (prefer(candidate, value)) value = candidate;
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
    Best<std::greater<int>> high(8);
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
    return 0;
}
