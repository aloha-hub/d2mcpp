// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/18-lambda/1.cpp
//
// Exercise/练习: cpp11 | 18 - lambda | 捕获列表
//
// Tips/提示:
// - `[x]` 按值捕获: 得到一份拷贝, lambda 内部改它不影响外部
// - `[&x]` 按引用捕获: 直接操作外部变量, 改它就是改外部
// - `[=]` / `[&]` 捕获所有用到的变量; `mutable` 允许修改按值捕获的成员
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/lambda
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/18-lambda.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker lambda-1
//

import std;
import d2x;


int main() {

    // 1. 按值捕获: 改的是副本, 外部不变
    int a = 1;
    auto by_value = [a]() { return a + 10; };

    d2x::check_eq(by_value(), 11, "by_value() == 11");
    d2x::check_eq(a, 1, "a == 1");

    // 2. 按引用捕获: 改的是外部变量
    int b = 1;
    D2X_YOUR_ANSWER by_ref = [&b]() { b += 10; }; // 提示: 捕获空参数的 lambda 用什么类型?

    by_ref();
    d2x::check_eq(b, 11, "b == 11");

    // 3. mutable: 允许修改按值捕获的成员(仍然不影响外部)
    int c = 1;
    auto counter = [c]() mutable { return ++c; };

    d2x::check_eq(counter(), 2, "counter() == 2");
    d2x::check_eq(counter(), 3, "counter() == 3");
    d2x::check_eq(c, 1, "c == 1");

    // 4. [&] 捕获所有用到的变量(按引用)
    int sum = 0;
    std::vector<int> v { 1, 2, 3 };

    std::for_each(v.begin(), v.end(), [&](int x) { sum += x; });
    d2x::check_eq(sum, 6, "sum == 6");

    d2x::wait();

    return 0;
}
