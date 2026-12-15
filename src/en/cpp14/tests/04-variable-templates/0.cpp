// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp14/tests/04-variable-templates/0.cpp
//
// Exercise/练习: cpp14 | 04 - variable templates | 变量模板
//
// Tips/提示:
// - `template<typename T> constexpr T pi = ...;` 定义一个「按类型参数化」的变量
// - 使用时要写 `pi<double>`, 变量模板不是函数, 不能靠实参推导
// - 标准库类型萃取的 _v 便捷变量模板自 C++17 引入；变量模板语法始于 C++14: `is_same_v<T, U>` 是变量模板
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/variable_template
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/04-variable-templates.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker variable-templates
//

import std;
import d2x;


// 定义一个按类型参数化的圆周率常量.
// 提示: 变量模板的声明形式是 template<typename T> constexpr T name = ...;
template<typename T>
D2X_YOUR_ANSWER pi = static_cast<T>(3.14159265358979323846);

int main() {

    // 1. 按类型取用
    d2x::check(pi<double> > 3.14, "pi<double> > 3.14");

    // 两种类型各自独立实例化, 精度不同: float 只有约 7 位有效数字
    d2x::check(std::abs(pi<float> - 3.141592653589793) > std::abs(pi<double> - 3.141592653589793),
               "pi<float> 的误差大于 pi<double>");

    // 2. 变量模板可以参与编译期计算
    constexpr double area = pi<double> * 2.0 * 2.0;
    d2x::check(area > 12.5, "area > 12.5");

    // 3. 类型萃取里到处都是变量模板: is_same_v / is_integral_v 都是 _v 变量模板
    d2x::check(std::is_integral_v<int>, "is_integral_v<int>");
    d2x::check(!std::is_integral_v<double>, "!is_integral_v<double>");

    // 4. 和「模板类 + 静态成员」的旧写法对比: 旧写法必须写 ::value
    d2x::check(std::is_same<int, int>::value, "is_same<int,int>::value");
    d2x::check(std::is_same_v<int, int>, "is_same_v<int,int>");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
