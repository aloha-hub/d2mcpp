// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/14-expression-templates/0.cpp
// Exercise/练习: templates | 14-expression-templates | Lazy Sums with Expression Templates
// Tips/提示: Store both subexpressions during composition and add matching elements only on access.
// Docs/文档: https://en.cppreference.com/w/cpp/language/auto
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/14-expression-templates.md
// Auto-Checker/自动检测命令: d2x checker templates-14-expression-templates-0

// 1. Store both subexpressions during composition and add matching elements only on access.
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
        return D2X_YOUR_ANSWER;
    }
};

template<class L, class R>
auto plus_columns(L a, R b) {
    return D2X_YOUR_ANSWER;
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
