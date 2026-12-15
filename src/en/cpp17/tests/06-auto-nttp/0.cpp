// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/06-auto-nttp/0.cpp
//
// Exercise/练习: cpp17 | 06 - auto NTTP | 非类型模板参数用 auto
//
// Tips/提示:
// - `template<auto N>` 让非类型模板参数的类型也由实参推导
// - 不用 auto 时必须写死类型: `template<int N>` 就只能接 int
// - C++17 的 auto NTTP 支持整型、指针、引用、枚举等, 不支持浮点(浮点直到 C++20)
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/template_parameters
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/06-auto-nttp.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker auto-nttp
//

import std;
import d2x;


// 类型由实参推导, 值在编译期可用
template<D2X_YOUR_ANSWER N>
struct Fixed {
    static constexpr auto value = N;
};

enum class Color { red = 1, green = 2 };

int main() {

    // 1. 整型
    d2x::check_eq(Fixed<42>::value, 42, "Fixed<42>::value == 42");

    // 2. 字符类型也被保留
    d2x::check(std::is_same_v<decltype(Fixed<'a'>::value), const char>, "Fixed<'a'> 的 value 是 char");

    // 3. 枚举值
    d2x::check(Fixed<Color::green>::value == Color::green, "Fixed<Color::green>");

    // 4. 与手写类型的模板对比: 这里不需要指定类型
    d2x::check_eq(Fixed<7>::value, 7, "Fixed<7>::value == 7");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
