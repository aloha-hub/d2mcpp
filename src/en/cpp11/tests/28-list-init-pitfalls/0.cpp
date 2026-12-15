// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/28-list-init-pitfalls/0.cpp
//
// Exercise/练习: cpp11 | 28 - list init pitfalls | () 与 {} 的差异
//
// Tips/提示:
// - 只要类里有 `initializer_list` 构造函数, 用 `{}` 时它会被**强力优先**选中,
//   即使其它构造函数看起来更匹配
// - `std::vector<int> v{10, 20}` 是「两个元素」, 而 `std::vector<int> v(10, 20)` 是「10 个 20」
// - `{}` 禁止窄化(如 `int x{3.14}`), `()` 允许
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/list_initialization
//   - https://en.cppreference.com/w/cpp/utility/initializer_list
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/28-list-init-pitfalls.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker list-init-pitfalls
//

import std;
import d2x;


class Widget {
    int count_;
public:
    // 1. 普通构造函数: 表示「一个数量」
    Widget(int n) : count_(n) {}

    // 2. initializer_list 构造函数: 表示「一组值」, 它的长度就是个数
    Widget(std::initializer_list<int> list) : count_(static_cast<int>(list.size())) {}

    int count() const { return count_; }
};

int main() {

    // 1. 圆括号: 命中普通构造函数, 数量就是 10
    Widget w1(10);
    d2x::check_eq(w1.count(), 10, "w1(10).count() == 10");

    // 2. 花括号: initializer_list 版本被优先选中, 数量变成 1(只有一个元素)
    Widget w2{10};
    d2x::check_eq(w2.count(), D2X_YOUR_ANSWER,
                  "w2{10}.count() 是多少? 注意 initializer_list 被优先选中");

    // 3. 花括号里多个值时, 表现更明显
    Widget w3{10, 20};
    d2x::check_eq(w3.count(), D2X_YOUR_ANSWER, "w3{10, 20}.count() 是多少?");

    // 4. 这是标准库容器的著名陷阱
    std::vector<int> v1(10, 20);   // 10 个元素, 每个都是 20
    d2x::check_eq(v1.size(), 10u, "v1(10, 20): 10 个元素");
    d2x::check_eq(v1[0], 20, "v1(10, 20): 每个元素都是 20");

    std::vector<int> v2{10, 20};   // 2 个元素: 10 和 20
    d2x::check_eq(v2.size(), D2X_YOUR_ANSWER, "v2{10, 20}: 有几个元素?");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
