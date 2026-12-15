// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/09-constexpr-lambda/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/09-constexpr-lambda/0.cpp
//
// 教学要点:
//   1. C++17 起 lambda 的 operator() 隐含 constexpr。
//   2. 无捕获 lambda 的调用不要求变量必须为 constexpr；带捕获需检查状态及生命周期。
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

    auto stateless = [](int x) { return x * 2; };
    static_assert(stateless(3) == 6, "普通 auto 的无捕获 lambda 也可常量调用");
    constexpr int changed = [i = 1]() mutable { return ++i; }();
    static_assert(changed == 2, "mutable 不禁止合法的常量求值");
    return 0;
}
