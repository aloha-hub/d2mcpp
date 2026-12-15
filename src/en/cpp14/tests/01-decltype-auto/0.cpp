// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/01-decltype-auto/0.cpp
//
// Exercise/练习: cpp14 | 01 - decltype(auto) | 保留引用与 cv 限定
//
// Tips/提示:
// - `auto x = expr;` 按值推导, 引用和 const 会被剥掉
// - `decltype(auto) x = expr;` 用 decltype 的规则推导, 引用和 const 会保留
// - 两者共同点: 都必须用 `=` 初始化, 不能用 `{}` 列表初始化
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/decltype
//   - https://en.cppreference.com/w/cpp/language/auto
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/01-decltype-auto.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker decltype-auto
//

import std;
import d2x;


// 返回容器的第一个元素.
// 用 auto 做返回类型会按值返回(拷贝); 想返回引用必须用 decltype(auto).
template<typename Container>
D2X_YOUR_ANSWER first(Container& c) {
    return c[0];
}

int main() {

    std::vector<int> v { 1, 2, 3 };

    // 1. auto 推导: 拿到的是拷贝, 改它不影响容器
    auto a = v[0];
    a = 100;
    d2x::check_eq(v[0], 1, "v[0] == 1");

    // 2. 换成能保留引用的写法: 让 b 成为 v[0] 的引用
    D2X_YOUR_ANSWER b = v[0]; // 提示: 这里要用 decltype 的推导规则

    b = 100;
    d2x::check_eq(v[0], 100, "v[0] == 100");

    // 3. 函数返回值也是同理: 让 first() 返回引用而不是拷贝
    first(v) = 999;
    d2x::check_eq(v[0], 999, "v[0] == 999");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
