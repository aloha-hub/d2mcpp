// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/04-ctad/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/04-ctad/0.cpp
//
// 教学要点:
//   1. 类模板可以省略模板实参列表, 由构造函数实参推导。
//   2. 每个元素类型独立推导: pair{1, 2.5} → pair<int, double>。
//   3. 推导依据是构造实参, 不会「从赋值目标反推」。

import std;
import d2x;


template<typename T>
struct Box {
    T value;
};

int main() {

    std::vector v1 { 1, 2, 3 };
    d2x::check_eq(v1.size(), 3u, "v1.size() == 3");
    d2x::check(std::is_same_v<decltype(v1), std::vector<int>>, "v1 是 vector<int>");

    std::pair p { 1, 2.5 };
    d2x::check_eq(p.first, 1, "p.first == 1");
    d2x::check(p.second == 2.5, "p.second == 2.5");
    d2x::check(std::is_same_v<decltype(p), std::pair<int, double>>, "p 是 pair<int, double>");

    Box b1 { 42 };
    d2x::check_eq(b1.value, 42, "b1.value == 42");

    Box b2 { 3.14 };
    d2x::check(std::is_same_v<decltype(b2), Box<double>>, "b2 是 Box<double>");

    std::pair ps { std::string("a"), 1 };
    d2x::check(std::is_same_v<decltype(ps.first), std::string>, "ps.first 是 string");

    return 0;
}
