// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/02-return-type-deduction/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/02-return-type-deduction/0.cpp
//
// 教学要点:
//   1. 返回类型写 `auto` 即可让编译器从 return 推导。
//   2. 所有 return 必须推导出同一类型 —— `1` 和 `2.5` 冲突, 统一成 double。
//   3. 推导结果就是 return 表达式的类型: int * int 仍是 int。

import std;
import d2x;


auto twice(int x) {
    return x * 2;
}

// 两个分支统一成 double
auto mixed(bool flag) {
    if (flag) {
        return 1.0;
    }
    return 2.5;
}

int main() {

    // 1. auto 返回类型推导
    d2x::check_eq(twice(21), 42, "twice(21) == 42");

    // 2. 推导结果是 int
    d2x::check(std::is_same_v<decltype(twice(1)), int>, "twice 的返回类型是 int");

    // 3. 统一类型后通过
    d2x::check_eq(mixed(true), 1.0, "mixed(true) == 1.0");

    return 0;
}