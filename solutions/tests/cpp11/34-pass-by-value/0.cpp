// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/34-pass-by-value/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/34-pass-by-value/0.cpp
//
// 教学要点:
//   1. 按值版本传 prvalue：C++17 起直接构造形参，再移动进容器一次；传 xvalue 则两次移动。
//   2. 按值版本传左值: 1 次拷贝 + 1 次移动(move 进容器)。
//   3. 两个重载版本传左值: 1 次拷贝 + 0 移动。
//   4. 按值版本在左值场景多一次「廉价移动」, 换来只维护一个函数。

import std;
import d2x;


struct CopyMoveCounter {
    static int copies;
    static int moves;

    std::string s;
    CopyMoveCounter() = default;
    explicit CopyMoveCounter(std::string v) : s(std::move(v)) {}

    CopyMoveCounter(const CopyMoveCounter& o) : s(o.s) { ++copies; }
    CopyMoveCounter(CopyMoveCounter&& o) noexcept : s(std::move(o.s)) { ++moves; }
};

int CopyMoveCounter::copies = 0;
int CopyMoveCounter::moves  = 0;

class Overloads {
    std::vector<CopyMoveCounter> items_;
public:
    void add(const CopyMoveCounter& v) { items_.push_back(v); }
    void add(CopyMoveCounter&& v)      { items_.push_back(std::move(v)); }
};

class ByValue {
    std::vector<CopyMoveCounter> items_;
public:
    void add(CopyMoveCounter v) { items_.push_back(std::move(v)); }
};

int main() {

    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    ByValue bv;
    bv.add(CopyMoveCounter("hi"));
    d2x::check_eq(CopyMoveCounter::copies, 0, "传右值时按值版本没有拷贝");
    d2x::check_eq(CopyMoveCounter::moves, 1, "传右值时发生 1 次移动");

    ByValue bv2;                                    // 用全新容器, 避免扩容干扰计数
    CopyMoveCounter lv("hi");                       // 先构造好, 不污染计数
    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    bv2.add(lv);
    d2x::check_eq(CopyMoveCounter::copies, 1, "传左值时 1 次拷贝");
    d2x::check_eq(CopyMoveCounter::moves, 1, "随后 move 进容器一次");

    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    Overloads ov;
    CopyMoveCounter lv2("hi");
    ov.add(lv2);
    d2x::check_eq(CopyMoveCounter::copies, 1, "两个重载版本传左值: 1 次拷贝");
    d2x::check_eq(CopyMoveCounter::moves, 0, "两个重载版本传左值: 0 次移动");

    d2x::check(true, "左值: 按值版 1 拷贝 + 1 移动 vs 双重重载版 1 拷贝 + 0 移动");

    ByValue bv_xvalue;
    CopyMoveCounter source("xvalue");
    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    bv_xvalue.add(std::move(source));
    d2x::check_eq(CopyMoveCounter::copies, 0, "xvalue 不拷贝");
    d2x::check_eq(CopyMoveCounter::moves, 2, "xvalue 移动构造形参，再移动进容器");
    return 0;
}
