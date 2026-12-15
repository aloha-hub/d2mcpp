// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/21-sfinae/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/21-sfinae/0.cpp
//
// 教学要点:
//   1. enable_if_t<cond, T> 在 cond 为 false 时没有 type, 触发替换失败。
//   2. 替换失败只让该候选退出重载决议, 不是编译错误 —— 这就是 SFINAE。
//   3. 两个重载条件互斥, 因此每次调用恰好只有一个存活。

import std;
import d2x;


template<typename T>
std::enable_if_t<std::is_integral_v<T>, std::string>
classify(T) {
    return "integral";
}

template<typename T>
std::enable_if_t<std::is_floating_point_v<T>, std::string>
classify(T) {
    return "floating";
}

int main() {

    d2x::check(classify(42) == "integral", "classify(42) == \"integral\"");

    d2x::check(classify(3.14) == "floating", "classify(3.14) == \"floating\"");

    d2x::check(classify(1L) == "integral", "classify(1L) == \"integral\"");

    static_assert(std::is_same_v<std::enable_if_t<true, int>, int>,
                  "enable_if_t<true, int> == int");

    return 0;
}
