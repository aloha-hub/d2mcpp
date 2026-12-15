// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/11-explicit-bool/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/11-explicit-bool/0.cpp
//
// 教学要点:
//   1. explicit operator bool 只在布尔语境生效。
//   2. 布尔语境: if / while / && / || / ! / 三元条件。
//   3. 非 explicit 的 operator bool 会允许隐式转 int, 从而参与算术 —— 通常是个 bug。

import std;
import d2x;


class Token {
    bool valid_;
public:
    explicit Token(bool v) : valid_(v) {}

    explicit operator bool() const {
        return valid_;
    }
};

int main() {

    Token good(true);
    Token bad(false);

    if (good) {
        d2x::check(true, "good 在 if 里为真");
    } else {
        d2x::check(false, "good 在 if 里为真");
    }

    d2x::check(!bad, "!bad");

    d2x::check(good && !bad, "good && !bad");

    d2x::check(static_cast<bool>(good), "static_cast<bool>(good)");

    d2x::check(true, "explicit 阻止隐式转 int");

    return 0;
}
