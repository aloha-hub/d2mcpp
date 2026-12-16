// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp14/tests/09-index-sequence/0.cpp
// Exercise/练习: cpp14 | 09-index-sequence | Projecting tuples with index_sequence
// Tips/提示: Expand get and generate the complete index pack.
// Docs/文档: https://en.cppreference.com/w/cpp/utility/integer_sequence
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/09-index-sequence.md
// Auto-Checker/自动检测命令: d2x checker cpp14-09-index-sequence-0

// 1. Expand get and generate the complete index pack.
import std;
import d2x;

template<class Tuple, std::size_t... I>
auto select_fields(const Tuple& row, std::index_sequence<I...>) {
    return std::make_tuple(D2X_YOUR_ANSWER);
}

template<class... T>
auto copy_fields(const std::tuple<T...>& row) {
    return select_fields(row, std::D2X_YOUR_ANSWER{});
}

bool run_case() {
    auto row = std::make_tuple(8, 'x', 13);
    auto keys = select_fields(row, std::index_sequence<2, 0>{});
    return keys == std::make_tuple(13, 8) && copy_fields(row) == row
        && copy_fields(std::tuple<>{}) == std::tuple<>{};
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
