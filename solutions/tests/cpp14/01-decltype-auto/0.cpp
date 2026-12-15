// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/01-decltype-auto/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/01-decltype-auto/0.cpp
//
// 教学要点:
//   1. `auto a = v[0];` 按值推导 —— 拿到的是 int 的拷贝。
//   2. `decltype(auto) b = v[0];` 用 decltype 规则 —— v[0] 是 `int&`, 绑定保留引用。
//   3. 函数返回类型同理: `decltype(auto)` 才能把 `c[0]` 的引用性带出函数。

import std;
import d2x;


template<typename Container>
decltype(auto) first(Container& c) {
    return c[0];
}

int main() {

    std::vector<int> v { 1, 2, 3 };

    // 1. auto 推导: 拷贝
    auto a = v[0];
    a = 100;
    d2x::check_eq(v[0], 1, "v[0] == 1");

    // 2. decltype(auto): 保留引用
    decltype(auto) b = v[0];

    b = 100;
    d2x::check_eq(v[0], 100, "v[0] == 100");

    // 3. 函数返回引用
    first(v) = 999;
    d2x::check_eq(v[0], 999, "v[0] == 999");

    return 0;
}
