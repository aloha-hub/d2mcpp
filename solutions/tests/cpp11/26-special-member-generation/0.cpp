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


// 计数实际调用的构造操作，不依赖标准容器移动后的具体状态。
struct MoveProbe {
    static inline int copies = 0;
    static inline int moves = 0;
    MoveProbe() = default;
    MoveProbe(const MoveProbe&) { ++copies; }
    MoveProbe(MoveProbe&&) noexcept { ++moves; }
    MoveProbe& operator=(const MoveProbe&) = default;
    MoveProbe& operator=(MoveProbe&&) = default;
};

struct Plain {
    std::string s;
    MoveProbe probe;
};

struct WithDtor {
    std::string s;
    MoveProbe probe;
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

    MoveProbe::copies = MoveProbe::moves = 0;
    WithDtor a;
    a.s = std::string("hello");

    WithDtor b = std::move(a);
    (void)b;

    d2x::check(MoveProbe::copies == 1 && MoveProbe::moves == 0,
               "WithDtor 调用了成员的拷贝构造");

    MoveProbe::copies = MoveProbe::moves = 0;
    Plain p;
    p.s = std::string("hello");

    Plain q = std::move(p);
    (void)q;

    d2x::check(MoveProbe::moves == 1 && MoveProbe::copies == 0,
               "Plain 默认移动调用了成员的移动构造");

    return 0;
}
