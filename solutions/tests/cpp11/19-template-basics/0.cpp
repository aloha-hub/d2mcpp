// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/19-template-basics/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/19-template-basics/0.cpp
//
// 教学要点:
//   1. 函数模板的 T 由实参推导。
//   2. 类模板必须显式写出实参: Box<std::string>。
//   3. Box<int> 与 Box<double> 是两个完全不同的类型。

import std;
import d2x;


template<typename T>
T max_of(T a, T b) {
    return a > b ? a : b;
}

template<typename T>
class Box {
    T value_;
public:
    explicit Box(T v) : value_(v) {}

    T get() const { return value_; }

    void set(T v) { value_ = v; }
};

int main() {

    d2x::check_eq(max_of(3, 7), 7, "max_of(3, 7) == 7");
    d2x::check(max_of(2.5, 1.5) == 2.5, "max_of(2.5, 1.5) == 2.5");

    Box<int> bi { 42 };
    d2x::check_eq(bi.get(), 42, "bi.get() == 42");

    Box<std::string> bs { std::string("hello") };
    d2x::check(bs.get() == "hello", "bs.get() == \"hello\"");

    d2x::check(!std::is_same_v<Box<int>, Box<double>>, "Box<int> 与 Box<double> 不同");

    d2x::check(std::is_same_v<std::pair<int, double>, std::pair<int, double>>, "pair 两个参数");

    std::vector<int> v;
    v.push_back(1);
    d2x::check_eq(v.size(), 1u, "v.size() == 1");

    return 0;
}
