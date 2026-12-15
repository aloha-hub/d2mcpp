// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/10-numeric-literals/0.cpp
//
// Exercise/练习: cpp17 | 10 - numeric literals | 二进制字面量与数字分隔符
//
// Tips/提示:
// - `0b1010` 是二进制字面量(C++14), `0x1A` 是十六进制
// - `1'000'000` 中的单引号是数字分隔符(C++14), 不改变数值, 只提高可读性
// - 分隔符可以出现在任意两位数字之间, 但不能出现在开头或结尾
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/integer_literal
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/10-numeric-literals.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker numeric-literals
//

import std;
import d2x;


int main() {

    // 1. 二进制字面量: 直接写出位模式
    int flags = D2X_YOUR_ANSWER;   // 提示: 用二进制表示十进制的 5
    d2x::check_eq(flags, 5, "flags == 5");

    // 2. 二进制权位: 按位或组合标志
    constexpr int READ    = 0b001;
    constexpr int WRITE   = 0b010;
    constexpr int EXECUTE = 0b100;

    int perm = READ | EXECUTE;
    d2x::check_eq(perm, 5, "perm == 5");
    d2x::check((perm & WRITE) == 0, "perm 没有 WRITE 位");

    // 3. 数字分隔符: 数值不变, 只是好读
    long long big = 1'000'000'000LL;
    d2x::check_eq(big, 1000000000LL, "big == 1000000000");

    // 4. 分隔符也可以用在十六进制和浮点上
    int hex = 0xFF'FF;
    d2x::check_eq(hex, 65535, "hex == 65535");

    double d = 3.141'592'653;
    d2x::check(d > 3.1415 && d < 3.1416, "3.141'592'653 约等于 3.14159");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
