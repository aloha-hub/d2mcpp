// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/30-move-assumptions/0.cpp
//
// Exercise/练习: cpp11 | 30 - move assumptions | 移动操作的清醒认识
//
// Tips/提示:
// - 移动不总是发生: 类型可能没有移动操作, 或移动被抑制, 于是静默退化成拷贝
// - 移动不总是廉价: `std::array` 的移动是**逐元素**移动, 复杂度是线性的
// - 移动不总被使用: 容器在需要强异常保证时, 只在移动操作 `noexcept` 时才用移动
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/utility/move
//   - https://en.cppreference.com/w/cpp/container/array
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/30-move-assumptions.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker move-assumptions
//

import std;
import d2x;


// 记录构造/移动/拷贝次数, 用来观察「到底发生了什么」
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

// 只声明了析构: 移动被抑制, std::move 会退化成拷贝
struct NoMove {
    std::string s;
    ~NoMove() {}
};

// 没有 noexcept 的移动构造: 容器在强异常保证场景下不会用它
struct ThrowingMove {
    std::string s;
    ThrowingMove() = default;
    ThrowingMove(const ThrowingMove& other) : s(other.s) {}
    ThrowingMove(ThrowingMove&& other) : s(std::move(other.s)) {}   // 缺 noexcept
};

int main() {

    // 1. std::array 的移动是线性的(逐元素), 不是「搬指针」
    Tracker::copies = Tracker::moves = 0;
    std::array<Tracker, 3> a1;
    auto a2 = std::move(a1);
    (void)a2;
    d2x::check_eq(Tracker::moves, D2X_YOUR_ANSWER,
                  "移动 std::array<Tracker,3> 时调用了多少次 Tracker 的移动?");

    // 2. vector 的移动是常数时间(只搬内部指针)
    Tracker::copies = Tracker::moves = 0;
    std::vector<Tracker> v1(3);
    auto v2 = std::move(v1);
    (void)v2;
    d2x::check_eq(Tracker::moves, D2X_YOUR_ANSWER,
                  "移动 vector 时调用了多少次元素移动? (只搬指针, 不动元素)");

    // 3. 声明析构 → 移动被抑制 → std::move 静默变成拷贝
    Tracker::copies = Tracker::moves = 0;
    std::vector<NoMove> n1(2);
    auto n2 = std::move(n1);      // vector 本身移动没问题, 元素没被碰
    (void)n2;

    NoMove single;
    single.s = "hello";
    NoMove moved = std::move(single);    // 这里退化成拷贝
    d2x::check(!single.s.empty(),
               "NoMove 被 move 后源对象仍完好 —— 移动退化成拷贝了");

    // 4. 缺 noexcept 的移动: is_nothrow_move_constructible 为假
    static_assert(!std::is_nothrow_move_constructible_v<ThrowingMove>,
                  "ThrowingMove 的移动不是 nothrow");
    static_assert(std::is_move_constructible_v<ThrowingMove>, "但它确实可移动");

    d2x::check(true, "移动的三种「不」：不存在 / 不更快 / 不被使用");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
