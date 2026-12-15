// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/09-constexpr-lambda/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/09-constexpr-lambda/0.cpp
//
// 教学要点:
//   1. C++17 起 lambda 的 operator() 隐含 constexpr。
//   2. 要让「lambda 对象」本身可用于常量表达式, 变量得声明为 constexpr。
//   3. 捕获也要求是常量, 才能保持 constexpr 可用。

import std;
import d2x;


int main() {

    constexpr auto square = [](int x) { return x * x; };

    static_assert(square(5) == 25, "square(5) 在编译期算得出来");

    d2x::check_eq(square(5), 25, "square(5) == 25");

    constexpr auto twice = [](auto x) { return x + x; };
    static_assert(twice(21) == 42, "twice(21) 在编译期");

    constexpr int n = square(3);
    int arr[n] {};
    d2x::check_eq(static_cast<int>(std::size(arr)), 9, "数组长度 == 9");

    constexpr int base = 10;
    constexpr auto add_base = [base](int x) { return x + base; };
    static_assert(add_base(5) == 15, "add_base(5) 在编译期");

    return 0;
}
