// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/06-auto-nttp/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/06-auto-nttp/0.cpp
//
// 教学要点:
//   1. `template<auto N>` 让非类型模板参数的类型也参与推导。
//   2. 实参的静态类型被完整保留: Fixed<'a'> 的 value 是 char。
//   3. 枚举、指针、引用都可以, 浮点在 C++20 前不支持。

import std;
import d2x;


template<auto N>
struct Fixed {
    static constexpr auto value = N;
};

enum class Color { red = 1, green = 2 };

int main() {

    d2x::check_eq(Fixed<42>::value, 42, "Fixed<42>::value == 42");

    d2x::check(std::is_same_v<decltype(Fixed<'a'>::value), const char>, "Fixed<'a'> 的 value 是 char");

    d2x::check(Fixed<Color::green>::value == Color::green, "Fixed<Color::green>");

    d2x::check_eq(Fixed<7>::value, 7, "Fixed<7>::value == 7");

    return 0;
}
