// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/07-enable-if/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Sequence {
    unsigned long long value;

    template<class T, std::enable_if_t<
        std::is_unsigned<T>::value && std::is_integral<T>::value
        && !std::is_same<T, bool>::value, int> = 0>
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
    return 0;
}
