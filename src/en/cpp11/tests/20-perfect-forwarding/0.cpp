// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/20-perfect-forwarding/0.cpp
//
// Exercise/练习: cpp11 | 20 - perfect forwarding | 转发引用与 std::forward
//
// Tips/提示:
// - `template<typename T> void f(T&& x)` 里的 `T&&` 不是右值引用, 而是**转发引用**
// - 转发引用能绑左值也能绑右值, 由实参的值类别决定 T 的推导结果
// - `std::forward<T>(x)` 把 T 里记下的值类别「原样」还原出来
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/utility/forward
//   - https://en.cppreference.com/w/cpp/language/reference#Forwarding_references
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/20-perfect-forwarding.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker perfect-forwarding
//

import std;
import d2x;


// 记录每个重载被调用了几次
int lvalue_calls = 0;
int rvalue_calls = 0;

void sink(int&)        { ++lvalue_calls; }
void sink(int&&)       { ++rvalue_calls; }

// 1. 转发引用: 把实参原样交给 sink
template<typename T>
void relay(T&& x) {
    D2X_YOUR_ANSWER;   // 提示: 保持 x 的值类别交给 sink, 不要 lost const/引用性
}

int main() {

    // 1. 传左值 -> 应该命中 sink(int&)
    int a = 1;
    relay(a);
    d2x::check_eq(lvalue_calls, 1, "lvalue_calls == 1");
    d2x::check_eq(rvalue_calls, 0, "rvalue_calls == 0");

    // 2. 传右值 -> 应该命中 sink(int&&)
    relay(2);
    d2x::check_eq(lvalue_calls, 1, "lvalue_calls == 1 (不变)");
    d2x::check_eq(rvalue_calls, 1, "rvalue_calls == 1");

    // 3. 用 std::move 把左值当右值转发
    relay(std::move(a));
    d2x::check_eq(rvalue_calls, 2, "rvalue_calls == 2");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
