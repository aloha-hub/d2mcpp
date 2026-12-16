// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/08-make-unique/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

bool run_case() {
    using Row = std::vector<int>;
    auto repeated = std::make_unique<Row>(3, 8);
    auto listed = std::make_unique<Row>(Row{3, 8});
    auto scratch = std::make_unique<int[]>(3);
    auto owner = std::move(repeated);
    return !repeated && *owner == Row{8, 8, 8}
        && *listed == Row{3, 8} && scratch[0] == 0 && scratch[2] == 0;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
