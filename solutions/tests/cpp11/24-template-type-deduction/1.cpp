// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/24-template-type-deduction/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/24-template-type-deduction/1.cpp
//
// 教学要点:
//   1. 按值传数组 → 退化成 const char*; 传引用 → 保留 const char[6]。
//   2. 数组引用让长度在编译期可算。
//   3. auto 的花括号初始化是 auto 与模板推导唯一的分歧点:
//      auto x = {27} 推导为 std::initializer_list<int>。
//   4. decltype(x) 是 int; decltype((x)) 是 int&。

import std;
import d2x;


template<typename T> struct type_of { using type = T; };

template<typename T> type_of<T> probe_val(T);   // 按值: 数组退化
template<typename T> type_of<T> probe_ref(T&);  // 传引用: 数组不退化

template<typename T, std::size_t N>
constexpr std::size_t array_size(T (&)[N]) noexcept {
    return N;
}

int main() {

    const char name[] = "hello";   // const char[6]

    static_assert(std::is_same_v<decltype(probe_val(name))::type, const char*>,
                  "按值传数组: T 退化为 const char*");
    static_assert(std::is_same_v<decltype(probe_ref(name))::type, const char[6]>,
                  "传引用: T 保留 const char[6]");

    static_assert(array_size(name) == 6, "name 有 6 个元素(含结尾 \\0)");

    auto x1 = 27;      // int
    auto x2 = {27};    // std::initializer_list<int>

    static_assert(std::is_same_v<decltype(x1), int>, "auto x1 = 27 是 int");
    static_assert(std::is_same_v<decltype(x2), std::initializer_list<int>>,
                  "auto x2 = {27} 是 initializer_list<int>");

    int x = 0;
    static_assert(std::is_same_v<decltype(x), int>,   "decltype(x) 是 int");
    static_assert(std::is_same_v<decltype((x)), int&>, "decltype((x)) 是 int&");

    d2x::check(x1 == 27, "x1 == 27");
    d2x::check(x2.size() == 1, "x2.size() == 1");
    (void)x;

    return 0;
}
