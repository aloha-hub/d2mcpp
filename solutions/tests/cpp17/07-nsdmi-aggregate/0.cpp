// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/07-nsdmi-aggregate/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/07-nsdmi-aggregate/0.cpp
//
// 教学要点:
//   1. 带 NSDMI 的聚合仍可用 `{}` 初始化, 省略成员取默认值。
//   2. 聚合初始化按声明顺序对应, 只能「从前往后」省略。
//   3. C++17 起带公开基类的聚合也能用列表初始化, 基类初始化器写 `{}`。

import std;
import d2x;


struct Config {
    int  width  = 800;
    int  height = 600;
    bool vsync  = true;
};

struct Extra {
    int id = 1;
};

struct Derived : Extra {
    int value = 10;
};

int main() {

    Config c1 {};
    d2x::check_eq(c1.width, 800, "c1.width == 800");
    d2x::check_eq(c1.height, 600, "c1.height == 600");
    d2x::check(c1.vsync, "c1.vsync");

    Config c2 { 1920 };
    d2x::check_eq(c2.width, 1920, "c2.width == 1920");
    d2x::check_eq(c2.height, 600, "c2.height == 600");

    Config c3 { 1280, 1080 };
    d2x::check_eq(c3.width, 1280, "c3.width == 1280");
    d2x::check_eq(c3.height, 1080, "c3.height == 1080");
    d2x::check(c3.vsync, "c3.vsync");

    Derived d1 { {}, 42 };
    d2x::check_eq(d1.id, 1, "d1.id == 1");
    d2x::check_eq(d1.value, 42, "d1.value == 42");

    return 0;
}
