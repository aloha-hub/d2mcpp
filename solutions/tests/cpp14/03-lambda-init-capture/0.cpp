// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/03-lambda-init-capture/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/03-lambda-init-capture/0.cpp
//
// 教学要点:
//   1. `[b = base + 5]` —— 捕获的是表达式结果, 不是 base 本身。
//   2. `[c = std::move(owner)]` —— 使闭包接管 move-only 对象所有权的方式；引用捕获则仅借用。
//   3. 初始化捕获可以起任意名字, 用于把外部变量改名后带进 lambda。

import std;
import d2x;


struct Counter {
    int value = 0;
};

int main() {

    // 1. 表达式初始化捕获
    int base = 10;

    auto add_base = [b = base + 5](int x) {
        return x + b;
    };

    d2x::check_eq(add_base(1), 16, "add_base(1) == 16");

    // 2. 移动捕获
    auto owner = std::make_unique<Counter>();
    owner->value = 7;

    auto read_owner = [c = std::move(owner)]() {
        return c->value;
    };

    d2x::check_eq(read_owner(), 7, "read_owner() == 7");
    d2x::check(owner == nullptr, "owner == nullptr");

    // 3. 改名捕获
    std::string msg = "hello";

    auto greet = [text = msg + "!"] {
        return text;
    };

    d2x::check(greet() == "hello!", "greet() == \"hello!\"");
    d2x::check(msg == "hello", "msg == \"hello\"");

    return 0;
}