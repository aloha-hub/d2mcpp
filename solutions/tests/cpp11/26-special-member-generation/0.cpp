// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/26-special-member-generation/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/26-special-member-generation/0.cpp
//
// 教学要点:
//   1. 声明移动操作 → 拷贝操作被 delete。
//   2. 声明析构 → 移动操作被抑制, 但 is_move_constructible 仍为 true(退化成拷贝)。
//   3. 判据: 看被移动后的源对象是否完好 —— 完好说明走的是拷贝。

import std;
import d2x;


struct Plain {
    std::string s;
};

struct WithDtor {
    std::string s;
    ~WithDtor() {}
};

struct MoveOnly {
    std::string s;
    MoveOnly() = default;
    MoveOnly(MoveOnly&&) = default;
};

int main() {

    static_assert(std::is_copy_constructible_v<Plain>, "Plain 可拷贝");
    static_assert(std::is_move_constructible_v<Plain>, "Plain 可移动");

    static_assert(std::is_move_constructible_v<MoveOnly>, "MoveOnly 可移动");
    d2x::check(!std::is_copy_constructible_v<MoveOnly>,
               "MoveOnly 的拷贝构造被 delete 了");

    WithDtor a;
    a.s = std::string("hello");

    WithDtor b = std::move(a);
    (void)b;

    d2x::check(a.s == "hello",
               "WithDtor 被 std::move 后源对象仍完好 —— 说明走的是拷贝");

    Plain p;
    p.s = std::string("hello");

    Plain q = std::move(p);
    (void)q;

    d2x::check(p.s.empty(),
               "Plain 被 std::move 后源对象被掏空 —— 这才是真正的移动");

    return 0;
}
