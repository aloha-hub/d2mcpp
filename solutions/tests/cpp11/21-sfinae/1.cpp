// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/21-sfinae/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/21-sfinae/1.cpp
//
// 教学要点:
//   1. 主模板默认 false_type。
//   2. 偏特化用 void_t<decltype(...)>: 表达式合法则匹配偏特化, 得到 true_type。
//   3. 表达式非法时偏特化不参与匹配, 回落主模板 —— SFINAE 的典型用法。

import std;
import d2x;


template<typename T, typename = void>
struct has_size : std::false_type {};

template<typename T>
struct has_size<T, std::void_t<decltype(std::declval<T>().size())>> : std::true_type {};

struct WithSize {
    std::size_t size() const { return 3; }
};

struct NoSize {
    int value = 1;
};

int main() {

    d2x::check(has_size<WithSize>::value, "has_size<WithSize>");

    d2x::check(!has_size<NoSize>::value, "!has_size<NoSize>");

    d2x::check(has_size<std::vector<int>>::value, "has_size<vector<int>>");
    d2x::check(!has_size<int>::value, "!has_size<int>");

    static_assert(has_size<WithSize>::value, "编译期就能判定");

    return 0;
}
