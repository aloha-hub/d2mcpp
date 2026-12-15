// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/00-structured-bindings/0.cpp
//
// Exercise/练习: cpp17 | 00 - structured bindings | 结构化绑定基础
//
// Tips/提示:
// - `auto [a, b] = expr;` 一次声明多个名字, 分别绑定到 expr 的各个部分
// - pair 有 2 个部分, tuple 有 3 个, 结构体按「非静态数据成员个数」, 数组按「元素个数」
// - 绑定的名字不是「新变量」的拷贝, 而是给各部分起的别名
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/structured_binding
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/00-structured-bindings.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker structured-bindings
//

import std;
import d2x;


struct Point {
    int x;
    int y;
};

int main() {

    // 1. 绑定到 pair: 用 auto 一次解出两个元素
    std::pair<int, std::string> user { 42, "momo" };

    auto [id, name] = D2X_YOUR_ANSWER; // 提示: 这里要绑定的是 user 本身

    d2x::check_eq(id, 42, "id == 42");
    d2x::check(name == "momo", "name == \"momo\"");

    // 2. 绑定到聚合结构体: 按成员声明顺序一一对应
    Point p { 3, 4 };

    auto [D2X_YOUR_ANSWER] = p; // 提示: 按成员顺序填入两个名字
    (void)px;
    (void)py;

    // 3. 绑定到 tuple: 三个部分需要三个名字
    std::tuple<int, double, char> rec { 7, 2.5, 'x' };

    auto [n, ratio, tag] = rec;

    d2x::check_eq(n, 7, "n == 7");
    (void)ratio;
    (void)tag;

    // 4. 绑定到数组: 元素个数就是绑定的名字个数
    int arr[3] { 10, 20, 30 };

    auto [a0, a1, a2] = arr;

    d2x::check_eq(a0, 10, "a0 == 10");
    d2x::check_eq(a1, 20, "a1 == 20");
    d2x::check_eq(a2, 30, "a2 == 30");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
