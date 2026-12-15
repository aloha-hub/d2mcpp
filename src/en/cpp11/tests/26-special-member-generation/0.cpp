// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/26-special-member-generation/0.cpp
//
// Exercise/练习: cpp11 | 26 - special member generation | 特殊成员函数的生成规则
//
// Tips/提示:
// - 移动操作只在「没有用户声明的拷贝操作、移动操作、析构」时才自动生成
// - 一旦用户声明了移动操作, 拷贝操作会被**隐式删除**(delete, 而非不生成)
// - 一旦用户声明了析构, 移动操作不再生成 —— 但 `is_move_constructible` 仍为 true,
//   因为「移动」会静默退化成拷贝。trait 判断表达式能力/异常规格；实际调用哪种构造用计数器确认
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/move_constructor#Implicitly-declared_move_constructor
//   - https://en.cppreference.com/w/cpp/language/copy_constructor#Implicitly-declared_copy_constructor
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/26-special-member-generation.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker special-member-generation
//

import std;
import d2x;


// 0. 什么都没声明: 拷贝与移动都自动生成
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

// 1. 只声明析构: 移动操作被抑制, 拷贝仍在
struct WithDtor {
    std::string s;
    MoveProbe probe;
    ~WithDtor() {}
};

// 2. 只声明移动构造: 拷贝构造被隐式删除
struct MoveOnly {
    std::string s;
    MoveOnly() = default;
    MoveOnly(MoveOnly&&) = default;
};

int main() {

    // 1. 什么都没声明 -> 两者都可用
    static_assert(std::is_copy_constructible_v<Plain>, "Plain 可拷贝");
    static_assert(std::is_move_constructible_v<Plain>, "Plain 可移动");

    // 2. 声明了移动构造 -> 拷贝构造被隐式删除
    static_assert(std::is_move_constructible_v<MoveOnly>, "MoveOnly 可移动");
    d2x::check(D2X_YOUR_ANSWER,
               "MoveOnly 的拷贝构造被删除了吗? 用 is_copy_constructible 判断");

    // 3. 关键陷阱: 声明了析构之后, is_move_constructible 仍然是 true
    //    (因为退化成拷贝), 应通过成员构造计数确认，不能靠源容器是否为空推断。
    MoveProbe::copies = MoveProbe::moves = 0;
    WithDtor a;
    a.s = std::string("hello");

    WithDtor b = std::move(a);   // 实际调用的是拷贝构造
    (void)b;

    d2x::check(D2X_YOUR_ANSWER,
               "WithDtor 被 std::move 后, MoveProbe 的 copies/moves 表明走的是拷贝还是移动?");

    // 4. 对照: Plain 没有声明析构, 默认移动调用了成员的移动构造
    MoveProbe::copies = MoveProbe::moves = 0;
    Plain p;
    p.s = std::string("hello");

    Plain q = std::move(p);
    (void)q;

    d2x::check(MoveProbe::moves == 1 && MoveProbe::copies == 0,
               "Plain 默认移动调用了成员的移动构造");

    // 5. 结论: 想做「既有日志/资源管理、又可移动」的类型,
    //    就要把移动操作显式 =default 出来 (见 1.cpp)

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
