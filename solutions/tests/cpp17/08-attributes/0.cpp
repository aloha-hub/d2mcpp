// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/08-attributes/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/08-attributes/0.cpp
//
// 教学要点:
//   1. [[nodiscard]] 标记「返回值不该被忽略」的函数, 丢弃返回值时编译器告警。
//   2. [[maybe_unused]] 表达「有意不使用」, 消除 -Wunused 噪音而不掩盖真实遗漏。
//   3. [[fallthrough]] 不是「制造贯穿」的语句 —— 它只是把已经存在的贯穿
//      标记为有意, 从而消除告警。

import std;
import d2x;


[[nodiscard]] int compute(int x) {
    return x * 2;
}

int main() {

    int r = compute(21);
    d2x::check_eq(r, 42, "r == 42");

    [[maybe_unused]] int debug_only = r * 2;

    d2x::check_eq(debug_only, 84, "debug_only == 84");

    int count = 0;
    switch (r) {
        case 42:
            count += 1;
            [[fallthrough]];
        case 0:
            count += 10;
            break;
        default:
            break;
    }
    d2x::check_eq(count, 11, "count == 11");

    return 0;
}
