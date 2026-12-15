// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/01-decltype-auto/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/01-decltype-auto/1.cpp
//
// 教学要点:
//   1. 转发函数的返回类型必须是 `decltype(auto)`, `auto` 会把引用剥成值。
//   2. `decltype(名字)` 得到声明类型; `decltype((名字))` 得到表达式类型(左值 → 引用)。
//   3. 这个括号规则是 decltype(auto) 在多返回语句函数里容易翻车的地方。

import std;
import d2x;


template<typename T>
decltype(auto) forward_to(T&& x) {
    return std::forward<T>(x);
}

int main() {

    // 1. 左值 → 返回左值引用
    int n = 10;
    forward_to(n) = 20;
    d2x::check_eq(n, 20, "n == 20");

    // 2. 右值 → 返回右值引用
    std::string s = forward_to(std::string("hello"));
    d2x::check(s == "hello", "s == \"hello\"");

    // 3. 括号规则
    const int ci = 5;

    std::remove_reference_t<decltype(ci)>  c1 = ci;
    std::remove_reference_t<decltype((ci))> c2 = ci;

    d2x::check(std::is_same_v<decltype(c1), const int>, "decltype(c1) == const int");
    d2x::check(std::is_same_v<decltype(c2), const int>, "decltype(c2) == const int");

    // 4. 表达式括号产生引用类型
    int i = 1;
    static_assert(std::is_same_v<decltype(i), int>);
    static_assert(std::is_same_v<decltype((i)), int&>);

    d2x::check(true, "括号规则");

    return 0;
}
