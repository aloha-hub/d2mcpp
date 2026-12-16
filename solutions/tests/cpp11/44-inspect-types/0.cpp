// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/44-inspect-types/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T>
bool inspect(T&& x) {
    using Param = decltype(x);
    using Expr = decltype((x));
    return std::is_same<Param, T&&>::value
        && std::is_same<Expr, T&>::value;
}

bool run_case() {
    const int n = 7;
    auto copy = n;
    auto& alias = n;
    static_assert(std::is_same<decltype(copy), int>::value, "copy");
    static_assert(std::is_same<decltype(alias), const int&>::value, "alias");
    return inspect(n) && inspect(7);
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
