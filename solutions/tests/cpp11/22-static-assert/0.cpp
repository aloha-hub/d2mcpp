// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/22-static-assert/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/22-static-assert/0.cpp
//
// 教学要点:
//   1. static_assert 在编译期检查, 失败直接编译错误。
//   2. 它不产生运行时代码, 是「编译期契约」。
//   3. 常用于锁住 sizeof / 类型关系 / 模板前提。

import std;
import d2x;


int main() {

    static_assert(sizeof(int) == 4, "本课程假设 int 是 4 字节");

    static_assert(sizeof(char) == 1, "char 必须恰好 1 字节");

    static_assert(std::is_same_v<decltype(1), int>, "字面量 1 的类型是 int");

    static_assert(std::is_integral_v<int>, "int 必须是整型");

    d2x::check(sizeof(char) == 1, "运行期再看一次: sizeof(char) == 1");

    return 0;
}
