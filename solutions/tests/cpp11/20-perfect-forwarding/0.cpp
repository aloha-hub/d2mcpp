// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/20-perfect-forwarding/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/20-perfect-forwarding/0.cpp
//
// 教学要点:
//   1. relay 的参数是转发引用, 值类别信息保存在 T 里。
//   2. std::forward<T>(x) 把这个信息还原, 左值仍左值、右值仍右值。
//   3. 直接用 x 传递会把右值降级为左值(具名变量是左值)。

import std;
import d2x;


int lvalue_calls = 0;
int rvalue_calls = 0;

void sink(int&)        { ++lvalue_calls; }
void sink(int&&)       { ++rvalue_calls; }

template<typename T>
void relay(T&& x) {
    sink(std::forward<T>(x));
}

int main() {

    int a = 1;
    relay(a);
    d2x::check_eq(lvalue_calls, 1, "lvalue_calls == 1");
    d2x::check_eq(rvalue_calls, 0, "rvalue_calls == 0");

    relay(2);
    d2x::check_eq(lvalue_calls, 1, "lvalue_calls == 1 (不变)");
    d2x::check_eq(rvalue_calls, 1, "rvalue_calls == 1");

    relay(std::move(a));
    d2x::check_eq(rvalue_calls, 2, "rvalue_calls == 2");

    return 0;
}
