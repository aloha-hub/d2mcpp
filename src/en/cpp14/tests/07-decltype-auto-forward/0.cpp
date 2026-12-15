// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/07-decltype-auto-forward/0.cpp
//
// Exercise/练习: cpp14 | 07 - decltype(auto) forward | 对 auto&& 形参使用 decltype
//
// Tips/提示:
// - 泛型 lambda 的形参写成 `auto&&` 才是转发引用, 才能保持左右值属性
// - 但 lambda 里没有可写的模板参数 `T`, 所以 `std::forward<T>(x)` 没法写
// - 答案是用 `decltype(x)`: 它已经编码了「传进来的是左值还是右值」
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/lambda#Lambda_capture
//   - https://en.cppreference.com/w/cpp/utility/forward
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/07-decltype-auto-forward.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker decltype-auto-forward
//

import std;
import d2x;


int lvalue_calls = 0;
int rvalue_calls = 0;

void sink(int&)  { ++lvalue_calls; }
void sink(int&&) { ++rvalue_calls; }

int main() {

    // 1. 错误的泛型 lambda: `auto x` 是**按值**, 右值性在进入 lambda 时就丢了
    auto bad = [](auto x) {
        sink(std::move(x));      // 即使 move 也只是把副本当右值
    };
    lvalue_calls = rvalue_calls = 0;
    bad(1);
    d2x::check_eq(rvalue_calls, 1, "bad: 副本被 move, 命中了右值重载");
    d2x::check_eq(lvalue_calls, 0, "bad: 没有左值调用");

    // 2. 正确做法: 形参用 auto&& + 转发时用 decltype(x)
    auto good = [](auto&& x) {
        D2X_YOUR_ANSWER;         // 提示: 用 decltype(x) 做模板实参, 把值类别还原
    };

    lvalue_calls = rvalue_calls = 0;
    int n = 1;
    good(n);
    d2x::check_eq(lvalue_calls, D2X_YOUR_ANSWER, "传左值时命中左值重载次数");
    d2x::check_eq(rvalue_calls, 0, "传左值时不应命中右值重载");

    good(2);
    d2x::check_eq(rvalue_calls, D2X_YOUR_ANSWER, "传右值时命中右值重载次数");

    // 3. 为什么 decltype(x) 有效: auto&& 让 x 的类型编码了值类别
    int a = 0;
    auto&& r1 = a;      // decltype(r1) 是 int&
    auto&& r2 = 1;      // decltype(r2) 是 int&&
    static_assert(std::is_lvalue_reference_v<decltype(r1)>, "绑定左值时是 int&");
    static_assert(!std::is_lvalue_reference_v<decltype(r2)>, "绑定右值时是 int&&");

    d2x::check(true, "auto&& 把值类别编码进了 decltype");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
