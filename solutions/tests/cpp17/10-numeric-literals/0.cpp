// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/10-numeric-literals/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/10-numeric-literals/0.cpp
//
// 教学要点:
//   1. 0b 前缀写二进制, 便于按位表达标志位。
//   2. 数字分隔符 ' 只提升可读性, 不改变数值。
//   3. 分隔符可用于十进制/十六进制/浮点, 但不能出现在首尾。

import std;
import d2x;


int main() {

    int flags = 0b101;
    d2x::check_eq(flags, 5, "flags == 5");

    constexpr int READ    = 0b001;
    constexpr int WRITE   = 0b010;
    constexpr int EXECUTE = 0b100;

    int perm = READ | EXECUTE;
    d2x::check_eq(perm, 5, "perm == 5");
    d2x::check((perm & WRITE) == 0, "perm 没有 WRITE 位");

    long long big = 1'000'000'000LL;
    d2x::check_eq(big, 1000000000LL, "big == 1000000000");

    int hex = 0xFF'FF;
    d2x::check_eq(hex, 65535, "hex == 65535");

    double d = 3.141'592'653;
    d2x::check(d > 3.1415 && d < 3.1416, "3.141'592'653 约等于 3.14159");

    return 0;
}
