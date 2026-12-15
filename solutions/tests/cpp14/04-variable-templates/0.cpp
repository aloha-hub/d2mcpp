// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/04-variable-templates/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/04-variable-templates/0.cpp
//
// 教学要点:
//   1. 变量模板的声明形式: `template<typename T> constexpr T name = ...;`
//   2. 使用时必须显式给出类型实参; 变量模板没有函数那样的推导。
//   3. 标准库的 `_v` 常量 (is_same_v 等) 就是变量模板的应用。

import std;
import d2x;


template<typename T>
constexpr T pi = static_cast<T>(3.14159265358979323846);

int main() {

    // 1. 按类型取用
    d2x::check(pi<double> > 3.14, "pi<double> > 3.14");

    // 两种类型各自独立实例化, 精度不同: float 只有约 7 位有效数字
    d2x::check(std::abs(pi<float> - 3.141592653589793) > std::abs(pi<double> - 3.141592653589793),
               "pi<float> 的误差大于 pi<double>");

    // 2. 编译期计算
    constexpr double area = pi<double> * 2.0 * 2.0;
    d2x::check(area > 12.5, "area > 12.5");

    // 3. _v 变量模板
    d2x::check(std::is_integral_v<int>, "is_integral_v<int>");
    d2x::check(!std::is_integral_v<double>, "!is_integral_v<double>");

    // 4. 旧写法对比
    d2x::check(std::is_same<int, int>::value, "is_same<int,int>::value");
    d2x::check(std::is_same_v<int, int>, "is_same_v<int,int>");

    return 0;
}