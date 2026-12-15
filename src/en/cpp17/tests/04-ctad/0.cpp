// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/04-ctad/0.cpp
//
// Exercise/练习: cpp17 | 04 - CTAD | 类模板实参推导
//
// Tips/提示:
// - C++17 起, 用类模板构造对象时可以省略 `<...>`, 编译器从构造函数实参推导
// - `std::pair p { 1, 2.5 }` 等价于 `std::pair<int, double> p { 1, 2.5 }`
// - 推导走的是构造函数(包括隐式生成的推导指引), 不是从赋值目标反推
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/class_template_argument_deduction
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/04-ctad.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker ctad
//

import std;
import d2x;


template<typename T>
struct Box {
    T value;
};

int main() {

    // 1. 标准库容器: C++17 之前必须写 vector<int>
    std::vector v1 { 1, 2, 3 };            // 推导为 vector<int>
    d2x::check_eq(v1.size(), 3u, "v1.size() == 3");
    d2x::check(std::is_same_v<decltype(v1), std::vector<int>>, "v1 是 vector<int>");

    // 2. pair: 两个元素类型不同时也能各自推导
    std::pair p { 1, 2.5 };                // 推导为 pair<int, double>
    d2x::check_eq(p.first, 1, "p.first == 1");
    d2x::check(p.second == 2.5, "p.second == 2.5");
    d2x::check(std::is_same_v<decltype(p), std::pair<int, double>>, "p 是 pair<int, double>");

    // 3. 自定义类模板: 让 Box 也能省略模板实参
    Box b1 { 42 };                          // 推导为 Box<int>
    d2x::check_eq(b1.value, 42, "b1.value == 42");

    D2X_YOUR_ANSWER b2 { 3.14 };            // 提示: 让 b2 推导成 Box<double>, 省略 <...>
    d2x::check(std::is_same_v<decltype(b2), Box<double>>, "b2 是 Box<double>");

    // 4. 字符串字面量推导成 const char*, 不是 std::string
    std::pair ps { std::string("a"), 1 };   // 显式给 string 才得到 string
    d2x::check(std::is_same_v<decltype(ps.first), std::string>, "ps.first 是 string");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
