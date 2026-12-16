// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/14-expression-templates/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Column {
    const std::array<int, 2>& values;
    int& reads;
    int operator[](std::size_t i) const {
        ++reads;
        return values[i];
    }
};

template<class L, class R>
struct Sum {
    L left;
    R right;
    int operator[](std::size_t i) const {
        return left[i] + right[i];
    }
};

template<class L, class R>
auto plus_columns(L a, R b) {
    return Sum<L, R>{a, b};
}

bool run_case() {
    int reads = 0;
    std::array<int, 2> a{{1, 4}}, b{{2, 5}}, c{{3, 6}};
    auto ab = plus_columns(Column{a, reads}, Column{b, reads});
    auto expr = plus_columns(ab, Column{c, reads});
    if (reads != 0 || expr[1] != 15 || reads != 3) return false;
    a[0] = 10;
    return expr[0] == 15 && reads == 6;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
