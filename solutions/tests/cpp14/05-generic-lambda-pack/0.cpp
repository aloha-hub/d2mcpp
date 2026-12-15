// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/05-generic-lambda-pack/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp14/tests/05-generic-lambda-pack/0.cpp
//
// 教学要点:
//   1. `[](auto... xs)` 让 operator() 变成带参数包的模板。
//   2. `(xs + ... + 0)` 是二元折叠, 空包时结果是 0。
//   3. `(bs && ...)` 是一元右折叠, 空包时结果是 true。

import std;
import d2x;


int main() {

    // 1. 变参泛型 lambda 求和
    auto sum = [](auto... xs) {
        return (xs + ... + 0);
    };

    d2x::check_eq(sum(1, 2, 3), 6, "sum(1, 2, 3) == 6");
    d2x::check_eq(sum(1.5, 2.5), 4.0, "sum(1.5, 2.5) == 4.0");

    // 2. 参数个数
    auto count = [](auto... xs) {
        return sizeof...(xs);
    };

    d2x::check_eq(count(), 0, "count() == 0");
    d2x::check_eq(count(1, 2, 3, 4), 4, "count(1,2,3,4) == 4");

    // 3. 全部为真
    auto all_true = [](auto... bs) {
        return (bs && ...);
    };

    d2x::check(all_true(true, true, true), "all_true(true,true,true)");
    d2x::check(!all_true(true, false, true), "!all_true(true,false,true)");

    // 4. 与普通函数模板等价
    auto call_with_1_2 = [](auto f) {
        return f(1, 2);
    };

    d2x::check_eq(call_with_1_2([](int a, int b) { return a + b; }), 3, "1 + 2 == 3");
    d2x::check_eq(call_with_1_2(sum), 3, "sum(1,2) == 3");

    return 0;
}
