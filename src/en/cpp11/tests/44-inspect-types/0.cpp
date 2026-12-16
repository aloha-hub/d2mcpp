// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp11/tests/44-inspect-types/0.cpp
// Exercise/练习: cpp11 | 44-inspect-types | Inspecting types with decltype and is_same
// Tips/提示: Supply the declared parameter, named expression and copy types.
// Docs/文档: https://en.cppreference.com/w/cpp/types/is_same
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp11/44-inspect-types.md
// Auto-Checker/自动检测命令: d2x checker cpp11-44-inspect-types-0

// 1. Supply the declared parameter, named expression and copy types.
import std;
import d2x;

template<class T>
bool inspect(T&& x) {
    using Param = decltype(x);
    using Expr = decltype((x));
    return std::is_same<Param, D2X_YOUR_ANSWER>::value
        && std::is_same<Expr, D2X_YOUR_ANSWER>::value;
}

bool run_case() {
    const int n = 7;
    auto copy = n;
    auto& alias = n;
    static_assert(std::is_same<decltype(copy), D2X_YOUR_ANSWER>::value, "copy");
    static_assert(std::is_same<decltype(alias), const int&>::value, "alias");
    return inspect(n) && inspect(7);
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
