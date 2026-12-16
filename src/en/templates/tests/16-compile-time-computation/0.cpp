// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/16-compile-time-computation/0.cpp
// Exercise/练习: templates | 16-compile-time-computation | Computing Column Offsets at Compile Time
// Tips/提示: Reserve one slot for the origin and one per endpoint, then accumulate the widths.
// Docs/文档: https://en.cppreference.com/w/cpp/language/constexpr
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/16-compile-time-computation.md
// Auto-Checker/自动检测命令: d2x checker templates-16-compile-time-computation-0

// 1. Reserve one slot for the origin and one per endpoint, then accumulate the widths.
import std;
import d2x;

template<std::size_t... Widths>
constexpr auto offsets() {
    constexpr std::size_t n = sizeof...(Widths);
    static_assert(n <= 32 && ((Widths <= 200) && ...), "report limits");
    std::array<std::size_t, n> widths{Widths...};
    std::array<std::size_t, D2X_YOUR_ANSWER> result{};
    for (std::size_t i = 0; i < n; ++i)
        result[i + 1] = D2X_YOUR_ANSWER;
    return result;
}

bool run_case() {
    constexpr auto at = offsets<3, 0, 2, 4>();
    static_assert(at[0] == 0 && at[1] == 3 && at[2] == 3);
    static_assert(at[3] == 5 && at[4] == 9);
    constexpr auto none = offsets<>();
    static_assert(none.size() == 1 && none[0] == 0);
    std::array<char, at.back()> row{};
    return row.size() == 9 && offsets<200>().back() == 200;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
