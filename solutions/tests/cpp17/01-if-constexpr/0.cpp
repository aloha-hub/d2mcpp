// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/01-if-constexpr/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/01-if-constexpr/0.cpp
//
// 教学要点:
//   1. `if constexpr` 在模板实例化时求值, 未被选中的分支被完全丢弃 —— 不参与编译。
//   2. 这正是它能做到「T = int 时不去编译 x.size()」的原因; 普通 if 做不到。
//   3. 条件必须是常量表达式。

import std;
import d2x;


template<typename T>
std::size_t describe(const T& x) {
    if constexpr (std::is_integral_v<T>) {
        (void)x;
        return 1;
    } else {
        return x.size();
    }
}

int main() {

    d2x::check_eq(describe(42), 1, "describe(42) == 1");
    d2x::check_eq(describe(std::string("hello")), 5, "describe(string) == 5");
    d2x::check_eq(describe(std::vector<int>{1, 2, 3}), 3, "describe(vector) == 3");

    static_assert(std::is_integral_v<int>, "int 是整型");

    return 0;
}
