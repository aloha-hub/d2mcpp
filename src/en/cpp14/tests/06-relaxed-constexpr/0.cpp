// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/06-relaxed-constexpr/0.cpp
//
// Exercise/练习: cpp14 | 06 - relaxed constexpr | 放宽的 constexpr 函数
//
// Tips/提示:
// - C++11 的 constexpr 函数体只能是「单条 return + 三目/递归」
// - C++14 起允许: 局部变量、循环、if/switch、多条语句、修改局部变量
// - 唯一保留的限制: 不能在 constexpr 函数里做「运行期才知道结果」的事(如读 stdin)
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/constexpr
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/06-relaxed-constexpr.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker relaxed-constexpr
//

import std;
import d2x;


// 1. C++11 风格: 只能写单条 return, 靠递归
constexpr int factorial_cxx11(int n) {
    return n <= 1 ? 1 : n * factorial_cxx11(n - 1);
}

// 2. C++14 风格: 可以有局部变量和循环 —— 补上循环那几行
constexpr int factorial_cxx14(int n) {
    D2X_YOUR_ANSWER result = 1;      // 提示: 累乘的初值, 类型 auto 也行
    for (int i = 2; i <= n; ++i) {
        result *= i;                  // 允许修改局部变量
    }
    return result;
}

// 3. C++14 允许 if / switch 和多条语句
constexpr int abs_value(int x) {
    if (x < 0) {
        return -x;
    }
    return x;
}

int main() {

    // 1. 两种写法结果一致
    d2x::check_eq(factorial_cxx11(5), 120, "cxx11: 5! == 120");
    d2x::check_eq(factorial_cxx14(5), 120, "cxx14: 5! == 120");

    // 2. 关键点: C++14 版本在编译期就算完了
    static_assert(factorial_cxx14(5) == 120, "编译期算出 5! == 120");

    // 3. if 分支也能用于 constexpr
    static_assert(abs_value(-7) == 7, "abs_value(-7) == 7");
    d2x::check_eq(abs_value(-3), 3, "abs_value(-3) == 3");

    // 4. 更多语句: 求 1..n 的和
    auto sum_upto = [](int n) constexpr {
        int s = 0;
        for (int i = 1; i <= n; ++i) {
            s += i;
        }
        return s;
    };

    static_assert(sum_upto(10) == 55, "1..10 的和是 55");
    d2x::check_eq(sum_upto(100), 5050, "sum_upto(100) == 5050");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
