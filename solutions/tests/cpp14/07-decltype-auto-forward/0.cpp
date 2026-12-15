// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/07-decltype-auto-forward/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/07-decltype-auto-forward/0.cpp
//
// 教学要点:
//   1. 泛型 lambda 用 `auto x` 会按值拷贝, 右值性丢失。
//   2. 用 `auto&&` 才是转发引用, 值类别被编码进 decltype(x)。
//   3. 因为 lambda 里没有模板参数 T, 所以写 std::forward<decltype(x)>(x)。

import std;
import d2x;


int lvalue_calls = 0;
int rvalue_calls = 0;

void sink(int&)  { ++lvalue_calls; }
void sink(int&&) { ++rvalue_calls; }

int main() {

    auto bad = [](auto x) {
        sink(std::move(x));
    };
    lvalue_calls = rvalue_calls = 0;
    bad(1);
    d2x::check_eq(rvalue_calls, 1, "bad: 副本被 move, 命中了右值重载");
    d2x::check_eq(lvalue_calls, 0, "bad: 没有左值调用");

    auto good = [](auto&& x) {
        sink(std::forward<decltype(x)>(x));
    };

    lvalue_calls = rvalue_calls = 0;
    int n = 1;
    good(n);
    d2x::check_eq(lvalue_calls, 1, "传左值时命中左值重载");
    d2x::check_eq(rvalue_calls, 0, "传左值时不应命中右值重载");

    good(2);
    d2x::check_eq(rvalue_calls, 1, "传右值时命中右值重载");

    int a = 0;
    auto&& r1 = a;
    auto&& r2 = 1;
    static_assert(std::is_lvalue_reference_v<decltype(r1)>, "绑定左值时是 int&");
    static_assert(!std::is_lvalue_reference_v<decltype(r2)>, "绑定右值时是 int&&");

    d2x::check(true, "auto&& 把值类别编码进了 decltype");

    return 0;
}
