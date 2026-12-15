// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/29-const-iterator/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/29-const-iterator/0.cpp
//
// 教学要点:
//   1. 非 const 容器用 cbegin()/cend() 直接拿 const_iterator。
//   2. C++11 起 insert 接受 const_iterator, 不必再强转。
//   3. 非成员 cbegin/cend 能同时服务容器与原生数组。

import std;
import d2x;


int main() {

    std::vector<int> values { 1983, 2003, 2011 };

    auto it = std::find(values.cbegin(), values.cend(), 2003);

    d2x::check(it != values.cend(), "找到了 2003");
    d2x::check_eq(*it, 2003, "*it == 2003");

    values.insert(it, 1998);

    d2x::check_eq(values.size(), 4u, "插入后 size == 4");
    d2x::check_eq(values[1], 1998, "values[1] == 1998");
    d2x::check_eq(values[2], 2003, "values[2] == 2003");

    static_assert(std::is_same_v<decltype(values.cbegin()), std::vector<int>::const_iterator>,
                  "cbegin() 返回 const_iterator");

    int arr[] { 1, 2, 3 };
    auto ait = std::find(std::cbegin(arr), std::cend(arr), 2);
    d2x::check_eq(*ait, 2, "数组也能用非成员 cbegin/cend");

    return 0;
}
