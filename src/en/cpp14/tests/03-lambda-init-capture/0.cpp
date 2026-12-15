// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/03-lambda-init-capture/0.cpp
//
// Exercise/练习: cpp14 | 03 - lambda init capture | lambda 初始化捕获
//
// Tips/提示:
// - `[x = expr]` 在捕获时用任意表达式初始化一个新成员, 不是只能捕获已有变量
// - 用 `[p = std::move(ptr)]` 可以把只能移动的对象「搬进」lambda
// - 初始化捕获的变量在 lambda 内部是成员, 不是外部变量的引用
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/lambda#Lambda_capture
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/03-lambda-init-capture.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker lambda-init-capture
//

import std;
import d2x;


struct Counter {
    int value = 0;
};

int main() {

    // 1. 用表达式初始化捕获: 捕获计算结果, 而不是变量本身
    int base = 10;

    auto add_base = [D2X_YOUR_ANSWER](int x) { // 提示: 捕获 base+5 这个值, 给它起名 b
        return x + b;
    };

    d2x::check_eq(add_base(1), 16, "add_base(1) == 16");

    // 2. 捕获时移动: unique_ptr 不能拷贝, 只能移动进 lambda
    auto owner = std::make_unique<Counter>();
    owner->value = 7;

    auto read_owner = [D2X_YOUR_ANSWER]() { // 提示: 用 std::move(owner) 初始化一个捕获名
        return c->value;
    };

    d2x::check_eq(read_owner(), 7, "read_owner() == 7");
    d2x::check(owner == nullptr, "owner == nullptr");

    // 3. 初始化捕获可以给捕获的变量改名, 避免与外层同名
    std::string msg = "hello";

    auto greet = [text = msg + "!"] {
        return text;
    };

    d2x::check(greet() == "hello!", "greet() == \"hello!\"");
    d2x::check(msg == "hello", "msg == \"hello\"");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
