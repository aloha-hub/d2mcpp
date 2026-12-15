// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/06-relaxed-constexpr/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/06-relaxed-constexpr/0.cpp
//
// 教学要点:
//   1. C++14 的 constexpr 函数可以声明局部变量、写循环、改局部状态。
//   2. 与 C++11 的递归写法结果一致, 但可读性大幅提升。
//   3. if/switch 同样可用; lambda 也可标注 constexpr。

import std;
import d2x;


constexpr int factorial_cxx11(int n) {
    return n <= 1 ? 1 : n * factorial_cxx11(n - 1);
}

constexpr int factorial_cxx14(int n) {
    auto result = 1;
    for (int i = 2; i <= n; ++i) {
        result *= i;
    }
    return result;
}

constexpr int abs_value(int x) {
    if (x < 0) {
        return -x;
    }
    return x;
}

int main() {

    d2x::check_eq(factorial_cxx11(5), 120, "cxx11: 5! == 120");
    d2x::check_eq(factorial_cxx14(5), 120, "cxx14: 5! == 120");

    static_assert(factorial_cxx14(5) == 120, "编译期算出 5! == 120");

    static_assert(abs_value(-7) == 7, "abs_value(-7) == 7");
    d2x::check_eq(abs_value(-3), 3, "abs_value(-3) == 3");

    auto sum_upto = [](int n) constexpr {
        int s = 0;
        for (int i = 1; i <= n; ++i) {
            s += i;
        }
        return s;
    };

    static_assert(sum_upto(10) == 55, "1..10 的和是 55");
    d2x::check_eq(sum_upto(100), 5050, "sum_upto(100) == 5050");

    return 0;
}
