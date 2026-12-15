// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/34-pass-by-value/0.cpp
//
// Exercise/练习: cpp11 | 34 - pass by value | 可拷贝且移动廉价的参数按值传递
//
// Tips/提示:
// - 三个版本对比: `const T&` + `T&&` 两个重载 / 通用引用模板 / **按值**
// - 按值版本只写一个函数: 左值→拷贝构造参数, 右值→移动构造参数, 之后 `std::move` 进容器
// - 代价: 左值调用时多一次移动(相对 `const T&` 版本), 对「总是要拷贝」的参数可以忽略
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/utility/move
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/34-pass-by-value.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker pass-by-value
//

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

// 方式一: 两个重载(左值拷贝 / 右值移动)
class Overloads {
    std::vector<CopyMoveCounter> items_;
public:
    void add(const CopyMoveCounter& v) { items_.push_back(v); }
    void add(CopyMoveCounter&& v)      { items_.push_back(std::move(v)); }
};

// 方式二: 按值传递 —— 只写一个函数
class ByValue {
    std::vector<CopyMoveCounter> items_;
public:
    void add(CopyMoveCounter v) { items_.push_back(std::move(v)); }   // 关键: move 进容器
};

int main() {

    // 1. 传右值: 按值版本走移动
    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    ByValue bv;
    bv.add(CopyMoveCounter("hi"));
    d2x::check_eq(CopyMoveCounter::copies, 0, "传右值时按值版本没有拷贝");
    d2x::check_eq(CopyMoveCounter::moves, D2X_YOUR_ANSWER,
                  "传右值时按值版本发生了几次移动? (临时对象直接移动构造形参)");

    // 2. 传左值: 按值版本需要一次拷贝(构造形参)
    ByValue bv2;                                    // 用全新容器, 避免扩容干扰计数
    CopyMoveCounter lv("hi");                       // 先构造好, 不污染计数
    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    bv2.add(lv);
    d2x::check_eq(CopyMoveCounter::copies, D2X_YOUR_ANSWER,
                  "传左值时按值版本发生了几次拷贝?");
    d2x::check_eq(CopyMoveCounter::moves, D2X_YOUR_ANSWER,
                  "随后 move 进容器一次, 共几次移动?");

    // 3. 左值版本来回对比: 两个重载的版本, 传左值只拷贝一次、不移动
    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    Overloads ov;
    CopyMoveCounter lv2("hi");
    ov.add(lv2);
    d2x::check_eq(CopyMoveCounter::copies, 1, "两个重载版本传左值: 1 次拷贝");
    d2x::check_eq(CopyMoveCounter::moves, 0, "两个重载版本传左值: 0 次移动");

    // 4. 结论: 按值版本在左值场景多一次移动, 换来「只写一个函数」的简洁
    d2x::check(true, "左值: 按值版 1 拷贝 + 1 移动 vs 双重重载版 1 拷贝 + 0 移动");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    ByValue bv_xvalue;
    CopyMoveCounter source("xvalue");
    CopyMoveCounter::copies = CopyMoveCounter::moves = 0;
    bv_xvalue.add(std::move(source));
    d2x::check_eq(CopyMoveCounter::copies, 0, "xvalue 不拷贝");
    d2x::check_eq(CopyMoveCounter::moves, 2, "xvalue 移动构造形参，再移动进容器");
    return 0;
}
