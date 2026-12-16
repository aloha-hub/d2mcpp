// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp14/tests/08-make-unique/0.cpp
// Exercise/练习: cpp14 | 08-make-unique | Factories and initialization with make_unique
// Tips/提示: Build a repeated row, an explicit list and a runtime-sized array.
// Docs/文档: https://en.cppreference.com/w/cpp/memory/unique_ptr/make_unique
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/08-make-unique.md
// Auto-Checker/自动检测命令: d2x checker cpp14-08-make-unique-0

// 1. Build a repeated row, an explicit list and a runtime-sized array.
import std;
import d2x;

bool run_case() {
    using Row = std::vector<int>;
    auto repeated = std::D2X_YOUR_ANSWER(3, 8);
    auto listed = std::make_unique<Row>(D2X_YOUR_ANSWER);
    auto scratch = std::make_unique<D2X_YOUR_ANSWER>(3);
    auto owner = std::move(repeated);
    return !repeated && *owner == Row{8, 8, 8}
        && *listed == Row{3, 8} && scratch[0] == 0 && scratch[2] == 0;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
