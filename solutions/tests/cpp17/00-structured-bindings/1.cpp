// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/00-structured-bindings/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/00-structured-bindings/1.cpp
//
// 教学要点:
//   1. `auto [x, y] = coord;` 是拷贝, 改 x/y 不动 coord。
//   2. `auto& [x, y] = coord;` 是引用, 绑定名直接指向 coord 的各部分。
//   3. range-for 里 `for (auto& [k, v] : m)` 同时拿到两个名字并保持可写,
//      是遍历关联容器最自然的写法。

import std;
import d2x;


int main() {

    // 1. 拷贝绑定
    std::pair<int, int> coord { 1, 2 };

    auto [x, y] = coord;

    x = 100;
    d2x::check_eq(coord.first, 1, "coord.first == 1");

    // 2. 引用绑定: auto& 才能改到 coord
    auto& [rx, ry] = coord;

    rx = 10;
    ry = 20;

    d2x::check_eq(coord.first, 10, "coord.first == 10");
    d2x::check_eq(coord.second, 20, "coord.second == 20");

    // 3. 遍历 map, 只读
    std::map<std::string, int> scores {
        { "alice", 90 },
        { "bob", 80 },
    };

    int total = 0;
    for (const auto& [who, score] : scores) {
        (void)who;
        total += score;
    }
    d2x::check_eq(total, 170, "total == 170");

    // 4. 遍历 map, 可写
    for (auto& [key, value] : scores) {
        (void)key;
        value += 5;
    }

    d2x::check_eq(scores["alice"], 95, "scores[\"alice\"] == 95");
    d2x::check_eq(scores["bob"], 85, "scores[\"bob\"] == 85");

    // 5. 遍历结构体元素
    struct Item { std::string name; int price; };
    std::vector<Item> items { { "pen", 3 }, { "book", 20 } };

    int sum = 0;
    for (const auto& [item_name, price] : items) {
        (void)item_name;
        sum += price;
    }
    d2x::check_eq(sum, 23, "sum == 23");

    return 0;
}
