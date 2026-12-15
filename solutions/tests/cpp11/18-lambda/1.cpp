// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/18-lambda/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/18-lambda/1.cpp
//
// 教学要点:
//   1. [x] 按值捕获 → 改的是副本。
//   2. [&x] 按引用捕获 → 改的是原变量。
//   3. mutable 让按值捕获的成员可改, 但依然不改外部。

import std;
import d2x;


int main() {

    int a = 1;
    auto by_value = [a]() { return a + 10; };

    d2x::check_eq(by_value(), 11, "by_value() == 11");
    d2x::check_eq(a, 1, "a == 1");

    int b = 1;
    auto by_ref = [&b]() { b += 10; };

    by_ref();
    d2x::check_eq(b, 11, "b == 11");

    int c = 1;
    auto counter = [c]() mutable { return ++c; };

    d2x::check_eq(counter(), 2, "counter() == 2");
    d2x::check_eq(counter(), 3, "counter() == 3");
    d2x::check_eq(c, 1, "c == 1");

    int sum = 0;
    std::vector<int> v { 1, 2, 3 };

    std::for_each(v.begin(), v.end(), [&](int x) { sum += x; });
    d2x::check_eq(sum, 6, "sum == 6");

    return 0;
}
