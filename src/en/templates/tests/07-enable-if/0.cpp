// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/07-enable-if/0.cpp
// Exercise/练习: templates | 07-enable-if | Constraining Constructors with enable_if
// Tips/提示: Combine the integral and unsigned predicates, exclude bool and inspect both positive and negative construction tests.
// Docs/文档: https://en.cppreference.com/w/cpp/types/enable_if
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/07-enable-if.md
// Auto-Checker/自动检测命令: d2x checker templates-07-enable-if-0

// 1. Combine the integral and unsigned predicates, exclude bool and inspect both positive and negative construction tests.
import std;
import d2x;

struct Sequence {
    unsigned long long value;

    template<class T, std::enable_if_t<
        D2X_YOUR_ANSWER
        && D2X_YOUR_ANSWER, int> = 0>
    explicit Sequence(T n) : value(n) {}
};

bool run_case() {
    static_assert(std::is_constructible<Sequence, unsigned>::value, "accept unsigned");
    static_assert(!std::is_constructible<Sequence, int>::value, "reject signed");
    static_assert(!std::is_constructible<Sequence, bool>::value, "reject flags");
    static_assert(!std::is_constructible<Sequence, double>::value, "reject floats");
    Sequence first(0u), next(static_cast<unsigned short>(17));
    return first.value == 0 && next.value == 17;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
