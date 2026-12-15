// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/00-structured-bindings/1.cpp
//
// Exercise/练习: cpp17 | 00 - structured bindings | 引用绑定与遍历
//
// Tips/提示:
// - `auto [a, b] = expr;` 会拷贝; 想改 expr 的内容要写成 `auto& [a, b] = expr;`
// - `for (auto& [k, v] : m)` 是访问 map 元素最自然的写法, 不用再写 it->first
// - 绑定名字的类型由各部分决定, 不是「全都是同一个类型」
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/structured_binding
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/00-structured-bindings.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker structured-bindings-1
//

import std;
import d2x;


int main() {

    // 1. 拷贝绑定: 改绑定名不影响原对象
    std::pair<int, int> coord { 1, 2 };

    auto [x, y] = coord; // 这里是拷贝, 改 x/y 不会影响 coord

    x = 100;
    d2x::check_eq(coord.first, 1, "coord.first == 1");

    // 2. 引用绑定: 通过绑定名修改原对象
    D2X_YOUR_ANSWER [rx, ry] = coord; // 提示: 要改到 coord 本身, 这里的 auto 需要加什么?

    rx = 10;
    ry = 20;

    d2x::check_eq(coord.first, 10, "coord.first == 10");
    d2x::check_eq(coord.second, 20, "coord.second == 20");

    // 3. 遍历 map: 一次拿到 key 和 value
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

    // 4. 遍历时修改 value: 需要非 const 的引用
    for (D2X_YOUR_ANSWER : scores) {
        value += 5;
    }

    d2x::check_eq(scores["alice"], 95, "scores[\"alice\"] == 95");
    d2x::check_eq(scores["bob"], 85, "scores[\"bob\"] == 85");

    // 5. 遍历结构体元素: 直接读字段名, 不必写 item.name
    struct Item { std::string name; int price; };
    std::vector<Item> items { { "pen", 3 }, { "book", 20 } };

    int sum = 0;
    for (const auto& [item_name, price] : items) {
        (void)item_name;
        sum += price;
    }
    d2x::check_eq(sum, 23, "sum == 23");

    d2x::wait();

    return 0;
}
