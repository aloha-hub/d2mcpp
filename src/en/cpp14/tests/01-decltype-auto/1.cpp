// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/01-decltype-auto/1.cpp
//
// Exercise/练习: cpp14 | 01 - decltype(auto) | 转发函数与返回值类型
//
// Tips/提示:
// - 转发函数要「原样」把参数的引用性传出去, 必须用 decltype(auto) 做返回类型
// - `auto&&` 推导参数 + `std::forward<decltype(x)>(x)` 返回, 是完美转发的固定套路
// - 括号影响很大: `return x;` 与 `return (x);` 在 decltype 里是两种结果
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/decltype
//   - https://en.cppreference.com/w/cpp/utility/forward
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/01-decltype-auto.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker decltype-auto-1
//

import std;
import d2x;


// 完美转发: 把参数原样交给调用方, 不拷贝、不丢失引用性
template<typename T>
D2X_YOUR_ANSWER forward_to(T&& x) {
    return std::forward<T>(x);
}

int main() {

    // 1. 传左值 → 拿到左值引用, 修改会影响原对象
    int n = 10;
    forward_to(n) = 20;
    d2x::check_eq(n, 20, "n == 20");

    // 2. 传右值 → 拿到右值引用, 这里只确认它能被移动出来
    std::string s = forward_to(std::string("hello"));
    d2x::check(s == "hello", "s == \"hello\"");

    // 3. decltype 与括号: 变量名不加括号是「声明类型」, 加括号是「表达式类型」
    const int ci = 5;

    std::remove_reference_t<decltype(ci)>  c1 = ci;   // const int
    std::remove_reference_t<decltype((ci))> c2 = ci;  // const int& 去掉引用后还是 const int

    d2x::check(std::is_same_v<decltype(c1), const int>, "decltype(c1) == const int");
    d2x::check(std::is_same_v<decltype(c2), const int>, "decltype(c2) == const int");

    // 4. 表达式的括号让 decltype 得到引用类型
    int i = 1;
    static_assert(std::is_same_v<decltype(i), int>,      "decltype(i) 是 int");
    static_assert(std::is_same_v<decltype((i)), int&>,   "decltype((i)) 是 int&");

    d2x::check(true, "括号规则");

    d2x::wait();

    return 0;
}
