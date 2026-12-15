// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/09-constexpr-lambda/0.cpp
//
// Exercise/练习: cpp17 | 09 - constexpr lambda | 常量表达式中的 lambda
//
// Tips/提示:
// - C++17 起 lambda 的 operator() 隐含 constexpr: 只要函数体允许, 就能在编译期求值
// - `constexpr auto f = [](int x) { return x * 2; };` 才能保证 f 本身是常量
// - 在 static_assert 里调用 lambda, 是确认它真的在编译期执行的最直接方式
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/lambda
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/09-constexpr-lambda.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker constexpr-lambda
//

import std;
import d2x;


int main() {

    // 1. 在编译期调用 lambda: 无捕获 lambda 可由普通 auto 或 constexpr auto 声明
    D2X_YOUR_ANSWER square = [](int x) { return x * x; };  // 提示: 声明 square 的占位类型，auto / constexpr auto 均可

    static_assert(square(5) == 25, "square(5) 在编译期算得出来");

    d2x::check_eq(square(5), 25, "square(5) == 25");

    // 2. 泛型 lambda 同样可以是 constexpr
    constexpr auto twice = [](auto x) { return x + x; };
    static_assert(twice(21) == 42, "twice(21) 在编译期");

    // 3. 用作数组长度
    constexpr int n = square(3);
    int arr[n] {};
    d2x::check_eq(static_cast<int>(std::size(arr)), 9, "数组长度 == 9");

    // 4. 带捕获的 lambda 常量求值需检查状态读取与对象生命周期
    constexpr int base = 10;
    constexpr auto add_base = [base](int x) { return x + base; };
    static_assert(add_base(5) == 15, "add_base(5) 在编译期");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    auto stateless = [](int x) { return x * 2; };
    static_assert(stateless(3) == 6, "普通 auto 的无捕获 lambda 也可常量调用");
    constexpr int changed = [i = 1]() mutable { return ++i; }();
    static_assert(changed == 2, "mutable 不禁止合法的常量求值");
    return 0;
}
