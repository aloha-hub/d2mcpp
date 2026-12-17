// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/14-expression-templates/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<std::size_t N>
struct Samples {
    static constexpr std::size_t size = N;
    const std::array<int, N>& data;
    int operator[](std::size_t i) const { return data[i]; }
};

template<class E>
struct Reversed {
    static constexpr std::size_t size = E::size;
    E child;
    int operator[](std::size_t i) const { return child[size - 1 - i]; }
};

template<class E>
auto backwards(E e) { return Reversed<E>{e}; }

template<std::size_t N, class E>
void evaluate(std::array<int, N>& out, const E& expr) {
    static_assert(N == E::size, "input and destination lengths must match");
    std::array<int, N> snapshot{};
    for (std::size_t i = 0; i < N; ++i)
        snapshot[i] = expr[i];
    out = snapshot;
}

bool run_case() {
    std::array<int, 3> a{{1, 2, 3}}, b{};
    auto reverse = backwards(Samples<3>{a});
    auto twice = backwards(reverse);
    static_assert(std::is_same<decltype(twice),
                  Reversed<Reversed<Samples<3>>>>::value, "nested nodes");
    a[0] = 7;
    evaluate(b, twice);
    if (b != a) return false;
    evaluate(a, reverse);
    if (a != std::array<int, 3>{{3, 2, 7}}) return false;
    evaluate(a, reverse);
    std::array<int, 0> empty{};
    evaluate(empty, backwards(Samples<0>{empty}));
    return a == b && empty.empty();
}

int main() {
    d2x::check(run_case(), "aliased reverse evaluation mismatch");
    return 0;
}
