// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/01-template-deduction/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T>
struct Identity { using type = T; };

template<class T, std::size_t N>
T sample_or(const std::array<T, N>& row, std::size_t i,
            typename Identity<T>::type fallback) {
    return i < N ? row[i] : fallback;
}

bool run_case() {
    const std::array<short, 2> levels{{4, 8}};
    std::array<std::string, 1> labels{{"live"}};
    std::array<short, 0> none{};
    static_assert(std::is_same<decltype(sample_or(levels, 1, -1)), short>::value,
                  "the row determines the type");
    static_assert(std::is_same<decltype(sample_or(labels, 1, "?")),
                               std::string>::value, "return an owned string");
    return sample_or(levels, 1, -1) == 8 && sample_or(levels, 2, -1) == -1
        && sample_or(none, 0, 9) == 9 && sample_or(labels, 0, "?") == "live"
        && sample_or(labels, 1, "?") == "?";
}

int main() {
    d2x::check(run_case(), "sample type or fallback mismatch");
    return 0;
}
