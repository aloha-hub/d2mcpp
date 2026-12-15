// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/05-generic-lambda-pack/0.cpp
//
// Exercise/练习: cpp14 | 05 - generic lambda pack | 泛型 lambda 与参数包
//
// Tips/提示:
// - `[](auto... xs)` 是合法的: 参数包也能用 auto, 编译器为它生成带包的模板
// - 展开参数包时通常借助 `(expr + ...)` 这种折叠表达式, 或递归
// - 同一个泛型 lambda 可以接收 0 个、2 个、5 个参数
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/lambda
//   - https://en.cppreference.com/w/cpp/language/parameter_pack
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/05-generic-lambda-pack.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker generic-lambda-pack
//

import std;
import d2x;


int main() {

    // 1. 变参泛型 lambda: 求和, 任意个数、任意类型
    auto sum = [](auto... xs) {
        return (D2X_YOUR_ANSWER); // 提示: 用折叠表达式把所有 xs 加起来
    };

    d2x::check_eq(sum(1, 2, 3), 6, "sum(1, 2, 3) == 6");
    d2x::check_eq(sum(1.5, 2.5), 4.0, "sum(1.5, 2.5) == 4.0");

    // 2. 统计参数个数: sizeof... 可以直接用
    auto count = [](auto... xs) {
        return sizeof...(xs);
    };

    d2x::check_eq(count(), 0, "count() == 0");
    d2x::check_eq(count(1, 2, 3, 4), 4, "count(1,2,3,4) == 4");

    // 3. 全部为真: 折叠成逻辑与
    auto all_true = [](auto... bs) {
        return (D2X_YOUR_ANSWER); // 提示: 把所有 bs 用 && 折起来
    };

    d2x::check(all_true(true, true, true), "all_true(true,true,true)");
    d2x::check(!all_true(true, false, true), "!all_true(true,false,true)");

    // 4. 变参泛型 lambda 与普通函数模板等价
    auto call_with_1_2 = [](auto f) {
        return f(1, 2);
    };

    d2x::check_eq(call_with_1_2([](int a, int b) { return a + b; }), 3, "1 + 2 == 3");
    d2x::check_eq(call_with_1_2(sum), 3, "sum(1,2) == 3");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
