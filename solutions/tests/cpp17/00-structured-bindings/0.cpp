// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/00-structured-bindings/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/00-structured-bindings/0.cpp
//
// 教学要点:
//   1. 结构化绑定右侧就是被解构的那个对象; `auto [id, name] = user;` 分配拷贝。
//   2. 聚合类型的绑定个数必须等于非静态数据成员个数, 少一个/多一个都编译错误。
//   3. tuple 按元素个数绑定, 数组按长度绑定 —— 三者规则一致, 都是「几个部分就几个名字」。

import std;
import d2x;


struct Point {
    int x;
    int y;
};

int main() {

    // 1. 绑定到 pair
    std::pair<int, std::string> user { 42, "momo" };

    auto [id, name] = user;

    d2x::check_eq(id, 42, "id == 42");
    d2x::check(name == "momo", "name == \"momo\"");

    // 2. 绑定到聚合结构体: 两个成员 → 两个名字
    Point p { 3, 4 };

    auto [px, py] = p;
    (void)px;
    (void)py;

    // 3. 绑定到 tuple: 三个部分 → 三个名字
    std::tuple<int, double, char> rec { 7, 2.5, 'x' };

    auto [n, ratio, tag] = rec;

    d2x::check_eq(n, 7, "n == 7");
    (void)ratio;
    (void)tag;

    // 4. 绑定到数组: 长度 3 → 三个名字
    int arr[3] { 10, 20, 30 };

    auto [a0, a1, a2] = arr;

    d2x::check_eq(a0, 10, "a0 == 10");
    d2x::check_eq(a1, 20, "a1 == 20");
    d2x::check_eq(a2, 30, "a2 == 30");

    return 0;
}
