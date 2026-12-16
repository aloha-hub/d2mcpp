// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/00-template-basics/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T, std::size_t N>
struct Batch {
    std::array<T, N> values;
};

template<class T, std::size_t N>
std::size_t count_zero(const Batch<T, N>& batch) {
    std::size_t count = 0;
    for (const auto& value : batch.values) {
        if (value == T{}) ++count;
    }
    return count;
}

bool run_case() {
    Batch<int, 3> a{{{0, 4, 0}}};
    Batch<char, 2> b{{{'0', '1'}}};
    Batch<int, 0> empty{};
    static_assert(!std::is_same<decltype(a), decltype(empty)>::value, "extent matters");
    return count_zero(a) == 2 && count_zero(b) == 0 && count_zero(empty) == 0;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
