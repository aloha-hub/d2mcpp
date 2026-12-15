// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/02-return-type-deduction/0.cpp
//
// Exercise/练习: cpp14 | 02 - return type deduction | auto 返回类型推导
//
// Tips/提示:
// - 返回类型写 auto, 编译器会从 return 语句推导出具体类型
// - 所有 return 语句必须推导出**同一种**类型, 否则编译错误
// - 返回类型推导要求**定义可见**, 只有声明没有定义时无法推导
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/function#Return_type_deduction
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/02-return-type-deduction.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker return-type-deduction
//

import std;
import d2x;


// 把参数乘 2 返回. 想让它自己推导返回类型, 返回类型那里该写什么?
D2X_YOUR_ANSWER twice(int x) {
    return x * 2;
}

// 错误示范: 两个 return 推导出不同类型 —— 改成统一类型
auto mixed(bool flag) {
    if (flag) {
        return 1;      // 推导为 int
    }
    return 2.5;        // 推导为 double → 冲突
}

int main() {

    // 1. auto 返回类型推导
    d2x::check_eq(twice(21), 42, "twice(21) == 42");

    // 2. 推导结果就是表达式的类型 —— 两个 int 相乘还是 int
    d2x::check(std::is_same_v<decltype(twice(1)), int>, "twice 的返回类型是 int");

    // 3. 修好 mixed(): 让两个分支返回同一类型
    d2x::check_eq(mixed(true), 1.0, "mixed(true) == 1.0");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
