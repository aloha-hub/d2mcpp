// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/09-index-sequence/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class Tuple, std::size_t... I>
auto select_fields(const Tuple& row, std::index_sequence<I...>) {
    return std::make_tuple(std::get<I>(row)...);
}

template<class... T>
auto copy_fields(const std::tuple<T...>& row) {
    return select_fields(row, std::index_sequence_for<T...>{});
}

bool run_case() {
    auto row = std::make_tuple(8, 'x', 13);
    auto keys = select_fields(row, std::index_sequence<2, 0>{});
    return keys == std::make_tuple(13, 8) && copy_fields(row) == row
        && copy_fields(std::tuple<>{}) == std::tuple<>{};
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
