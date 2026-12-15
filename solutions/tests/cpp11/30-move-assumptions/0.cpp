// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/30-move-assumptions/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/30-move-assumptions/0.cpp
//
// 教学要点:
//   1. std::array 的移动是逐元素的线性复杂度(3 次元素移动)。
//   2. vector 的移动只搬内部指针, 元素一次都不动(0 次)。
//   3. 声明析构 → 移动被抑制, std::move 退化成拷贝。
//   4. 缺 noexcept 的移动会失去「强异常保证场景下的可用性」。

import std;
import d2x;


struct Tracker {
    static int copies;
    static int moves;

    std::array<int, 5> data { 1, 2, 3, 4, 5 };

    Tracker() = default;
    Tracker(const Tracker&) { ++copies; }
    Tracker(Tracker&&) noexcept { ++moves; }
    Tracker& operator=(const Tracker&) { ++copies; return *this; }
    Tracker& operator=(Tracker&&) noexcept { ++moves; return *this; }
};

int Tracker::copies = 0;
int Tracker::moves  = 0;

struct NoMove {
    std::string s;
    ~NoMove() {}
};

struct ThrowingMove {
    std::string s;
    ThrowingMove() = default;
    ThrowingMove(const ThrowingMove& other) : s(other.s) {}
    ThrowingMove(ThrowingMove&& other) : s(std::move(other.s)) {}
};

int main() {

    // 1. array: 3 个元素, 每个都要移动一次
    Tracker::copies = Tracker::moves = 0;
    std::array<Tracker, 3> a1;
    auto a2 = std::move(a1);
    (void)a2;
    d2x::check_eq(Tracker::moves, 3, "array 移动调用了 3 次元素移动");

    // 2. vector: 只搬指针, 元素不动
    Tracker::copies = Tracker::moves = 0;
    std::vector<Tracker> v1(3);
    auto v2 = std::move(v1);
    (void)v2;
    d2x::check_eq(Tracker::moves, 0, "vector 移动没有触碰任何元素");

    // 3. 声明析构 → 移动被抑制
    NoMove single;
    single.s = "hello";
    NoMove moved = std::move(single);
    d2x::check(!single.s.empty(),
               "NoMove 被 move 后源对象仍完好 —— 移动退化成拷贝了");
    (void)moved;

    // 4. 缺 noexcept
    static_assert(!std::is_nothrow_move_constructible_v<ThrowingMove>,
                  "ThrowingMove 的移动不是 nothrow");
    static_assert(std::is_move_constructible_v<ThrowingMove>, "但它确实可移动");

    d2x::check(true, "移动的三种「不」：不存在 / 不更快 / 不被使用");

    return 0;
}
