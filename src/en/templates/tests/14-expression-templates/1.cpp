// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/14-expression-templates/1.cpp
// Exercise/练习: templates | 14-expression-templates | Protect unread elements during in-place reversal
// Tips/提示: Map indices through the reverse node, check the extent and stage all reads before writing back.
// Docs/文档: https://en.cppreference.com/w/cpp/language/templates
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/14-expression-templates.md
// Auto-Checker/自动检测命令: d2x checker templates-14-expression-templates-1

// 1. Map indices through the reverse node, check the extent and stage all reads before writing back.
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
    static constexpr std::size_t size = D2X_YOUR_ANSWER;
    E child;
    int operator[](std::size_t i) const { return child[D2X_YOUR_ANSWER]; }
};

template<class E>
auto backwards(E e) { return Reversed<E>{e}; }

template<std::size_t N, class E>
void evaluate(std::array<int, N>& out, const E& expr) {
    static_assert(D2X_YOUR_ANSWER, "input and destination lengths must match");
    std::array<int, N> snapshot{};
    for (std::size_t i = 0; i < N; ++i)
        D2X_YOUR_ANSWER;
    out = D2X_YOUR_ANSWER;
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
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
