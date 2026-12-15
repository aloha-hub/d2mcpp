// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/28-list-init-pitfalls/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/28-list-init-pitfalls/0.cpp
//
// 教学要点:
//   1. 有 initializer_list 构造函数时, {} 会强力优先选它。
//   2. 于是 w2{10} 的 count 是 1(一个元素), 而不是 10。
//   3. vector(10, 20) 是 10 个 20; vector{10, 20} 是两个元素。
//   4. 结论: 构造「带数量的容器」时要用 (), 别用 {}。

import std;
import d2x;


class Widget {
    int count_;
public:
    Widget(int n) : count_(n) {}

    Widget(std::initializer_list<int> list) : count_(static_cast<int>(list.size())) {}

    int count() const { return count_; }
};

int main() {

    Widget w1(10);
    d2x::check_eq(w1.count(), 10, "w1(10).count() == 10");

    Widget w2{10};
    d2x::check_eq(w2.count(), 1, "w2{10}.count() == 1(一个元素)");

    Widget w3{10, 20};
    d2x::check_eq(w3.count(), 2, "w3{10, 20}.count() == 2");

    std::vector<int> v1(10, 20);
    d2x::check_eq(v1.size(), 10u, "v1(10, 20): 10 个元素");
    d2x::check_eq(v1[0], 20, "v1(10, 20): 每个元素都是 20");

    std::vector<int> v2{10, 20};
    d2x::check_eq(v2.size(), 2u, "v2{10, 20}: 2 个元素");

    return 0;
}
