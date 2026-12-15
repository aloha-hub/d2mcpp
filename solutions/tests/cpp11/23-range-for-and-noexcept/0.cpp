// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/23-range-for-and-noexcept/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/23-range-for-and-noexcept/0.cpp
//
// 教学要点:
//   1. `auto` 拷贝 / `auto&` 可改 / `const auto&` 只读免拷贝。
//   2. 范围 for 适用于数组、容器、initializer_list 等一切可 begin/end 的对象。
//   3. noexcept 是承诺; noexcept(expr) 是编译期询问。

import std;
import d2x;


int main() {

    std::vector<int> v { 1, 2, 3 };

    int sum = 0;
    for (auto x : v) {
        sum += x;
    }
    d2x::check_eq(sum, 6, "sum == 6");

    for (auto& y : v) {
        y *= 10;
    }
    d2x::check_eq(v[0], 10, "v[0] == 10");
    d2x::check_eq(v[2], 30, "v[2] == 30");

    int count = 0;
    for (const auto& z : v) {
        (void)z;
        ++count;
    }
    d2x::check_eq(count, 3, "count == 3");

    int arr[3] { 7, 8, 9 };
    int asum = 0;
    for (auto n : arr) {
        asum += n;
    }
    d2x::check_eq(asum, 24, "asum == 24");

    auto nothrow_fn = []() noexcept { return 42; };
    d2x::check_eq(nothrow_fn(), 42, "nothrow_fn() == 42");

    static_assert(noexcept(nothrow_fn()), "nothrow_fn 是不抛异常的");

    auto throwing_fn = []() { return 1; };
    static_assert(!noexcept(throwing_fn()), "未标 noexcept 的函数不算 noexcept");

    d2x::check(true, "noexcept 运算符");

    return 0;
}
