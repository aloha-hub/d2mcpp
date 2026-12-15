// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/18-lambda/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/18-lambda/0.cpp
//
// 教学要点:
//   1. lambda 用 auto 接住 —— 闭包类型无法写出名字。
//   2. 无捕获 lambda 可隐式转成函数指针。
//   3. 想显式指定返回类型用尾置语法 `-> T`。

import std;
import d2x;


int main() {

    auto square = [](int x) {
        return x * x;
    };

    d2x::check_eq(square(7), 49, "square(7) == 49");

    int (*fp)(int) = square;
    d2x::check_eq(fp(6), 36, "fp(6) == 36");

    auto cast_to_int = [](double a, double b) -> int {
        return static_cast<int>(a + b);
    };

    d2x::check_eq(cast_to_int(1.5, 2.5), 4, "cast_to_int(1.5, 2.5) == 4");

    int immediate = [](int x) { return x + 1; }(41);
    d2x::check_eq(immediate, 42, "immediate == 42");

    std::vector<int> v { 1, 2, 3, 4, 5, 6 };

    auto first_even = std::find_if(v.begin(), v.end(), [](int x) {
        return x % 2 == 0;
    });

    d2x::check_eq(*first_even, 2, "*first_even == 2");

    return 0;
}
