// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/07-nsdmi-aggregate/0.cpp
//
// Exercise/练习: cpp17 | 07 - aggregate NSDMI | 聚合类型与默认成员初始化
//
// Tips/提示:
// - C++14 起聚合类型允许非静态数据成员带默认初始化器 (NSDMI)
// - C++17 起聚合可以用 `Base { ... }` 形式做基类初始化, 聚合的定义也放宽了
// - 聚合初始化时, 写出成员按顺序对应; 省略的成员取默认初始化器
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/aggregate_initialization
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/07-nsdmi-aggregate.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker nsdmi-aggregate
//

import std;
import d2x;


struct Config {
    int  width  = 800;      // 默认成员初始化器
    int  height = 600;
    bool vsync  = true;
};

struct Extra {
    int id = 1;
};

// C++17: 聚合可以有公开基类, 基类的成员也能在初始化列表里指定
struct Derived : Extra {
    int value = 10;
};

int main() {

    // 1. 全部使用默认值
    Config c1 {};
    d2x::check_eq(c1.width, 800, "c1.width == 800");
    d2x::check_eq(c1.height, 600, "c1.height == 600");
    d2x::check(c1.vsync, "c1.vsync");

    // 2. 只覆盖第一个成员, 其余取默认值
    Config c2 { 1920 };
    d2x::check_eq(c2.width, 1920, "c2.width == 1920");
    d2x::check_eq(c2.height, 600, "c2.height == 600");

    // 3. 覆盖部分成员
    Config c3 { D2X_YOUR_ANSWER, 1080 };   // 提示: 让 c3.vsync 保持默认 true, 只改宽高
    d2x::check_eq(c3.width, 1280, "c3.width == 1280");
    d2x::check_eq(c3.height, 1080, "c3.height == 1080");
    d2x::check(c3.vsync, "c3.vsync");

    // 4. 带基类的聚合初始化(C++17)
    Derived d1 { {}, 42 };
    d2x::check_eq(d1.id, 1, "d1.id == 1");
    d2x::check_eq(d1.value, 42, "d1.value == 42");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
