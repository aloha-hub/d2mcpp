// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/18-lambda/0.cpp
//
// Exercise/练习: cpp11 | 18 - lambda | lambda 表达式基础
//
// Tips/提示:
// - `[捕获](参数) -> 返回类型 { 函数体 }`, 返回类型可省略(由 return 推导)
// - 没有捕获的 lambda 可以隐式转换成函数指针
// - lambda 的类型是唯一的闭包类型, 不能写出名字, 通常用 auto 接住
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/lambda
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/18-lambda.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker lambda
//

import std;
import d2x;


int main() {

    // 1. 最简 lambda: 参数 + 函数体
    auto square = [](int x) {
        return x * x;
    };

    d2x::check_eq(square(7), 49, "square(7) == 49");

    // 2. 无捕获 lambda 可以转成函数指针
    int (*fp)(int) = square;
    d2x::check_eq(fp(6), 36, "fp(6) == 36");

    // 3. 显式指定返回类型: 用尾置语法
    D2X_YOUR_ANSWER cast_to_int = [](double a, double b) -> int { // 提示: 用什么类型接住一个 lambda?
        return static_cast<int>(a + b);
    };

    d2x::check_eq(cast_to_int(1.5, 2.5), 4, "cast_to_int(1.5, 2.5) == 4");

    // 4. 立即调用(IIFE): 定义完马上执行
    int immediate = [](int x) { return x + 1; }(41);
    d2x::check_eq(immediate, 42, "immediate == 42");

    // 5. 与 STL 算法配合: 就地写判据, 不用另起函数
    std::vector<int> v { 1, 2, 3, 4, 5, 6 };

    auto first_even = std::find_if(v.begin(), v.end(), [](int x) {
        return x % 2 == 0;
    });

    d2x::check_eq(*first_even, 2, "*first_even == 2");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
