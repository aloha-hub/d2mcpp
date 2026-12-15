// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/23-range-for-and-noexcept/0.cpp
//
// Exercise/练习: cpp11 | 23 - range-for and noexcept | 范围 for 与 noexcept
//
// Tips/提示:
// - `for (auto x : c)` 是范围 for: 自动从 c 拿到 begin/end 并解引用
// - `auto x` 是拷贝; `auto& x` 可修改; `const auto& x` 只读且不拷贝
// - `noexcept` 声明函数「承诺不抛异常」, `noexcept(expr)` 运算符则在编译期问「它抛不抛」
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/range-for
//   - https://en.cppreference.com/w/cpp/language/noexcept_spec
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/23-range-for-and-noexcept.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker range-for-and-noexcept
//

import std;
import d2x;


int main() {

    // 1. 范围 for 的三种写法
    std::vector<int> v { 1, 2, 3 };

    int sum = 0;
    for (auto x : v) {          // 拷贝
        sum += x;
    }
    d2x::check_eq(sum, 6, "sum == 6");

    for (D2X_YOUR_ANSWER y : v) {   // 提示: 用引用才能改到 v 本身
        y *= 10;
    }
    d2x::check_eq(v[0], 10, "v[0] == 10");
    d2x::check_eq(v[2], 30, "v[2] == 30");

    // 2. 只读不拷贝: const auto&
    int count = 0;
    for (const auto& z : v) {
        (void)z;
        ++count;
    }
    d2x::check_eq(count, 3, "count == 3");

    // 3. 数组、initializer_list 同样能用范围 for
    int arr[3] { 7, 8, 9 };
    int asum = 0;
    for (auto n : arr) {
        asum += n;
    }
    d2x::check_eq(asum, 24, "asum == 24");

    // 4. noexcept: 声明「不抛异常」
    auto nothrow_fn = []() noexcept { return 42; };
    d2x::check_eq(nothrow_fn(), 42, "nothrow_fn() == 42");

    // 5. noexcept(expr) 在编译期判断某个表达式是否 noexcept
    static_assert(noexcept(nothrow_fn()), "nothrow_fn 是不抛异常的");

    auto throwing_fn = []() { return 1; };   // 未声明 noexcept
    static_assert(!noexcept(throwing_fn()), "未标 noexcept 的函数不算 noexcept");

    d2x::check(true, "noexcept 运算符");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}