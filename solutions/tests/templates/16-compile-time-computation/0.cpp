// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/16-compile-time-computation/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<std::size_t... Widths>
constexpr auto offsets() {
    constexpr std::size_t n = sizeof...(Widths);
    static_assert(n <= 32 && ((Widths <= 200) && ...), "report limits");
    std::array<std::size_t, n> widths{Widths...};
    std::array<std::size_t, n + 1> result{};
    for (std::size_t i = 0; i < n; ++i)
        result[i + 1] = result[i] + widths[i];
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
    return 0;
}
