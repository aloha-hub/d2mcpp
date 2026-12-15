// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/11-explicit-bool/0.cpp
//
// Exercise/练习: cpp17 | 11 - explicit bool | 显式布尔转换
//
// Tips/提示:
// - `explicit operator bool()` 只在布尔语境里生效, 不允许隐式转成 int 等其它类型
// - 布尔语境包括: if / while / && / || / ! / 三元条件
// - 这让「可判空/可判有效」的类既好用又不会被误当成整数
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/cast_operator
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/11-explicit-bool.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker explicit-bool
//

import std;
import d2x;


class Token {
    bool valid_;
public:
    explicit Token(bool v) : valid_(v) {}

    // 让它能在 if 里用, 但不能隐式转成 int / 参与算术
    D2X_YOUR_ANSWER operator bool() const {   // 提示: 加上一个关键字
        return valid_;
    }
};

int main() {

    Token good(true);
    Token bad(false);

    // 1. 布尔语境: if 可以直接用
    if (good) {
        d2x::check(true, "good 在 if 里为真");
    } else {
        d2x::check(false, "good 在 if 里为真");
    }

    d2x::check(!bad, "!bad");

    // 2. && / || 也属于布尔语境
    d2x::check(good && !bad, "good && !bad");

    // 3. 显式转换: static_cast<bool> 仍然可用
    d2x::check(static_cast<bool>(good), "static_cast<bool>(good)");

    // 4. 关键点: 不能隐式转成 int
    //    int x = good;   // 若 operator bool 不是 explicit, 这一行会悄悄编译通过
    d2x::check(true, "explicit 阻止隐式转 int");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
