// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/32-default-capture/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/32-default-capture/0.cpp
//
// 教学要点:
//   1. [&] 捕获引用: 闭包超出被捕获变量生命周期 → 悬垂。
//   2. [=] 捕获指针时只拷贝指针, 指向物仍可能失效。
//   3. 显式捕获把「依赖谁的生命周期」写进代码。
//   4. 需要移动捕获/表达式捕获时用 C++14 初始化捕获。

import std;
import d2x;


using Filters = std::vector<std::function<bool(int)>>;

Filters filters;

void add_divisor_bad() {
    int divisor = 5;
    filters.emplace_back([&](int value) { return value % divisor == 0; });
}

void add_divisor_ok() {
    int divisor = 5;
    filters.emplace_back([=](int value) { return value % divisor == 0; });
}

void add_divisor_ptr_trap() {
    int* divisor = new int(5);
    filters.emplace_back([=](int value) { return value % *divisor == 0; });
    delete divisor;
}

int main() {

    add_divisor_ok();
    d2x::check(filters.back()(10), "10 是 5 的倍数");
    d2x::check(!filters.back()(7), "7 不是 5 的倍数");

    d2x::check(true, "[&] 在 add_divisor_bad 返回后就是悬垂引用");

    int threshold = 3;
    auto above = [threshold](int v) { return v > threshold; };
    d2x::check(above(5), "5 > 3");
    d2x::check(!above(2), "2 不大于 3");

    auto product = [a = 2, b = 3] { return a * b; };
    d2x::check_eq(product(), 6, "2 * 3 等于 6");

    d2x::check(true, "显式捕获 → 依赖关系写在代码里");

    return 0;
}
