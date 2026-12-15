// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/20-perfect-forwarding/1.cpp
//
// Exercise/练习: cpp11 | 20 - perfect forwarding | 转发引用与普通右值引用的区别
//
// Tips/提示:
// - `T&&` 只在**模板参数推导**下才是转发引用; 换成 `std::vector<int>&&` 就是纯右值引用
// - `const T&&` 不是转发引用(有 const 就不是)
// - `auto&&` 同样是转发引用: `auto&& x = expr;` 会按值类别推导
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/reference#Forwarding_references
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/20-perfect-forwarding.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker perfect-forwarding-1
//

import std;
import d2x;


// 1. 转发引用: 左值传进来 T = int&, 右值传进来 T = int
template<typename T>
struct deduced {
    static constexpr bool is_lvalue_ref = std::is_lvalue_reference_v<T>;
};

template<typename T>
deduced<T> deduce(T&&) { return {}; }

int main() {

    int a = 1;

    // 1. 传左值: T 被推导为 int&
    static_assert(std::is_same_v<decltype(deduce(a)), deduced<int&>>,
                  "传左值时 T == int&");

    // 2. 传右值: T 被推导为 int
    static_assert(std::is_same_v<decltype(deduce(2)), deduced<int>>,
                  "传右值时 T == int");

    d2x::check(true, "转发引用的推导规则");

    // 3. auto&& 也是转发引用
    auto&& r1 = a;              // 绑左值 -> int&
    auto&& r2 = 2;              // 绑右值 -> int&&

    static_assert(std::is_lvalue_reference_v<decltype(r1)>, "r1 是左值引用");
    static_assert(!std::is_lvalue_reference_v<decltype(r2)>, "r2 不是左值引用");

    r1 = 100;
    d2x::check_eq(a, 100, "a == 100 (通过 r1 修改)");

    // 4. 不是转发引用的反例: 非模板的右值引用
    //    std::vector<int>&& vr = a;   // 错误: 右值引用不能绑左值
    std::vector<int> v { 1, 2 };
    std::vector<int>&& vr = std::move(v);   // ok: 显式转成右值
    d2x::check_eq(vr.size(), 2u, "vr.size() == 2");

    // 5. const T&& 不是转发引用 —— 无法绑定左值
    //    const int&& cr = a;          // 错误
    const int&& cr = 5;             // ok: 只能绑右值
    d2x::check_eq(cr, 5, "cr == 5");

    d2x::wait();

    return 0;
}
