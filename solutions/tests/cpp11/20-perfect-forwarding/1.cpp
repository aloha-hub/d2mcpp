// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/20-perfect-forwarding/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/20-perfect-forwarding/1.cpp
//
// 教学要点:
//   1. 传左值时 T 推导为 int&; 传右值时 T 推导为 int。
//   2. auto&& 与 T&& 同规则。
//   3. 有 const 或不是模板推导上下文时, && 就是纯右值引用。

import std;
import d2x;


template<typename T>
struct deduced {
    static constexpr bool is_lvalue_ref = std::is_lvalue_reference_v<T>;
};

template<typename T>
deduced<T> deduce(T&&) { return {}; }

int main() {

    int a = 1;

    static_assert(std::is_same_v<decltype(deduce(a)), deduced<int&>>,
                  "传左值时 T == int&");

    static_assert(std::is_same_v<decltype(deduce(2)), deduced<int>>,
                  "传右值时 T == int");

    d2x::check(true, "转发引用的推导规则");

    auto&& r1 = a;
    auto&& r2 = 2;

    static_assert(std::is_lvalue_reference_v<decltype(r1)>, "r1 是左值引用");
    static_assert(!std::is_lvalue_reference_v<decltype(r2)>, "r2 不是左值引用");

    r1 = 100;
    d2x::check_eq(a, 100, "a == 100 (通过 r1 修改)");

    std::vector<int> v { 1, 2 };
    std::vector<int>&& vr = std::move(v);
    d2x::check_eq(vr.size(), 2u, "vr.size() == 2");

    const int&& cr = 5;
    d2x::check_eq(cr, 5, "cr == 5");

    return 0;
}
