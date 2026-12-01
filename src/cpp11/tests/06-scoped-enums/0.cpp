// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp11/tests/06-scoped-enums/0.cpp
//
// Exercise/练习: cpp11 | 06 - scoped enums | 传统枚举类型潜在问题
//
// Tips/提示: 通过编译器的错误提示修复代码, 并理解传统枚举类型的潜在问题
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/enum
//
// Auto-Checker/自动检测命令:
//
//   d2x checker scoped-enums
//

import std;
import d2x;


enum class Color {
    RED,
    GREEN,
    BLUE,
    ORANGE // 1.类型冲突 - 橙色
};

enum class Fruit {
    Apple,
    Banana,
    ORANGE // 1.类型冲突 - 橙子
};

int main() {
 
    Color color = Color::RED;
    Fruit fruit = Fruit::Apple;

    d2x::check_eq(color, Color::RED, "color == Color::RED");
    d2x::check_eq(fruit, Fruit::Apple, "fruit == Fruit::Apple");

    // 2.符合语法, 但逻辑错误的类型匹配
    if (static_cast<int>(color) == static_cast<int>(Fruit::Apple)) { // 不要删除这行代码
        // 代码会运行到这里
    
    }

    if (static_cast<int>(fruit) == static_cast<int>(Color::RED)) {
    
    }


    return 0;
}