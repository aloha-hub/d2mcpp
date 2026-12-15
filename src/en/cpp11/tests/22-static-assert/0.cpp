// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/22-static-assert/0.cpp
//
// Exercise/练习: cpp11 | 22 - static_assert | 编译期断言
//
// Tips/提示:
// - `static_assert(cond, "msg")` 在**编译期**检查 cond, 失败时直接报错并打印 msg
// - 它不产生运行时代码, 也没有运行期开销
// - 可以写在命名空间、类内、函数体内; 常用来锁住尺寸/对齐/类型假设
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/static_assert
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/22-static-assert.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker static-assert
//

import std;
import d2x;


int main() {

    // 1. 基础用法: 条件为真则通过
    static_assert(sizeof(int) == 4, "本课程假设 int 是 4 字节");

    // 2. 补一条断言: 锁住「char 一定是 1 字节」
    D2X_YOUR_ANSWER   // 提示: 用 static_assert 表达 sizeof(char) == 1

    // 3. 用于检查类型关系
    static_assert(std::is_same_v<decltype(1), int>, "字面量 1 的类型是 int");

    // 4. 常用来给模板加「契约」: 不满足条件的实例化在编译期就失败
    static_assert(std::is_integral_v<int>, "int 必须是整型");

    // 5. 与运行期 assert 的区别: static_assert 不产生任何运行时代码
    d2x::check(sizeof(char) == 1, "运行期再看一次: sizeof(char) == 1");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}