// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/24-template-type-deduction/1.cpp
//
// Exercise/练习: cpp11 | 24 - template type deduction | 数组退化与 auto 的例外
//
// Tips/提示:
// - 按值传参时数组会退化成指针; 传引用 `T&` 时能保留真正的数组类型(带长度)
// - `auto` 的推导**几乎**照搬模板推导, 但花括号初始化是唯一的例外:
//   `auto x = {27};` 推导成 `std::initializer_list<int>`, 而不是 `int`
// - `decltype(x)` 得到声明类型; `decltype((x))` 得到表达式类型(变量是左值, 故为引用)
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/template_argument_deduction
//   - https://en.cppreference.com/w/cpp/language/auto
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/24-template-type-deduction.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker template-type-deduction-1
//

import std;
import d2x;


template<typename T> struct type_of { using type = T; };

template<typename T> type_of<T> probe_val(T);   // 按值: 数组退化
template<typename T> type_of<T> probe_ref(T&);  // 传引用: 数组不退化

// 利用「数组引用」在编译期拿到数组长度
template<typename T, std::size_t N>
constexpr std::size_t array_size(T (&)[N]) noexcept {
    return N;
}

int main() {

    const char name[] = "hello";   // 类型是 const char[6]

    // 1. 数组退化
    static_assert(std::is_same_v<decltype(probe_val(name))::type, D2X_YOUR_ANSWER>,
                  "按值传数组: T 退化成了什么?");
    static_assert(std::is_same_v<decltype(probe_ref(name))::type, D2X_YOUR_ANSWER>,
                  "传引用: T 保留了数组长度吗?");

    // 2. 传引用时能在编译期拿到数组长度
    static_assert(array_size(name) == D2X_YOUR_ANSWER, "name 有多少个元素?");

    // 3. auto 的花括号例外 —— 这是 auto 与模板推导唯一不同之处
    auto x1 = 27;      // int
    auto x2 = {27};    // 猜: 这里是什么类型?

    static_assert(std::is_same_v<decltype(x1), int>, "auto x1 = 27 是 int");
    static_assert(std::is_same_v<decltype(x2), D2X_YOUR_ANSWER>,
                  "auto x2 = {27} 推导成了什么?");

    // 4. decltype 的一对括号差别
    int x = 0;
    static_assert(std::is_same_v<decltype(x), D2X_YOUR_ANSWER>,   "decltype(x)");
    static_assert(std::is_same_v<decltype((x)), D2X_YOUR_ANSWER>, "decltype((x))");

    d2x::check(x1 == 27, "x1 == 27");
    d2x::check(x2.size() == 1, "x2.size() == 1");
    (void)x;

    d2x::wait();

    return 0;
}
