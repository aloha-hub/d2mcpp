// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/24-template-type-deduction/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/24-template-type-deduction/0.cpp
//
// 教学要点:
//   1. 情景一(T&): 实参是引用则忽略引用; const 被保留进 T。
//      probe_ref(x) → int; probe_ref(cx) → const int; probe_ref(rx) → const int。
//   2. 情景二(T&&): 左值实参 → T 是左值引用(int&); 右值实参 → T 是非引用(int)。
//   3. 情景三(按值): 引用与 cv 修饰全被丢弃, 因为形参是独立拷贝。

import std;
import d2x;


template<typename T> struct type_of { using type = T; };

template<typename T> type_of<T> probe_ref(T&);
template<typename T> type_of<T> probe_univ(T&&);
template<typename T> type_of<T> probe_val(T);

int main() {

    int x = 27;
    const int cx = x;
    const int& rx = cx;

    static_assert(std::is_same_v<decltype(probe_ref(x))::type, int>,        "probe_ref(x) → int");
    static_assert(std::is_same_v<decltype(probe_ref(cx))::type, const int>, "probe_ref(cx) → const int");
    static_assert(std::is_same_v<decltype(probe_ref(rx))::type, const int>, "probe_ref(rx) → const int");

    static_assert(std::is_same_v<decltype(probe_univ(x))::type, int&>, "左值 → T 是 int&");
    static_assert(std::is_same_v<decltype(probe_univ(27))::type, int>, "右值 → T 是 int");

    static_assert(std::is_same_v<decltype(probe_val(cx))::type, int>, "按值传参丢掉 const");

    d2x::check(true, "模板类型推导三种情景");

    return 0;
}
