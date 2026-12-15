// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/27-smart-pointers/0.cpp
//
// Exercise/练习: cpp11 | 27 - smart pointers | 独占所有权 unique_ptr
//
// Tips/提示:
// - `unique_ptr<T>` 表示**独占**所有权: 只能移动, 不能拷贝
// - 出作用域自动 `delete`, 异常路径也不例外 —— 这是它相对裸指针的核心价值
// - 工场函数返回 `unique_ptr<Base>` 是很常见的设计: 调用方自然获得所有权
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/memory/unique_ptr
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/27-smart-pointers.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker smart-pointers
//

import std;
import d2x;


struct Base {
    virtual ~Base() = default;
    virtual std::string name() const { return "Base"; }
};

struct Sock : Base {
    std::string name() const override { return "Sock"; }
};

// 工场函数: 返回独占所有权
std::unique_ptr<Base> make_sock() {
    return std::unique_ptr<Base>(new Sock());
}

int main() {

    // 1. 基本用法: 像裸指针一样解引用
    auto p = make_sock();
    d2x::check(p->name() == "Sock", "p->name() == \"Sock\"");
    d2x::check(static_cast<bool>(p), "p 非空");

    // 2. 只能移动, 不能拷贝
    static_assert(!std::is_copy_constructible_v<std::unique_ptr<int>>,
                  "unique_ptr 不可拷贝");
    static_assert(std::is_move_constructible_v<std::unique_ptr<int>>,
                  "unique_ptr 可移动");

    // 3. 移动之后源指针变为空
    auto q = std::move(p);
    d2x::check(D2X_YOUR_ANSWER, "移动后源指针 p 应该是什么状态?");
    d2x::check(q->name() == "Sock", "q 接管了所有权");

    // 4. 出作用域自动释放: 用自定义删除器观察
    int freed = 0;
    {
        auto custom = std::unique_ptr<Sock, std::function<void(Sock*)>>(
            new Sock(),
            [&freed](Sock* s) {
                ++freed;
                delete s;
            });
        (void)custom;
    }
    d2x::check_eq(freed, 1, "离开作用域时删除器被调用一次");

    // 5. reset 会释放旧对象
    freed = 0;
    auto r = std::unique_ptr<Sock, std::function<void(Sock*)>>(
        new Sock(), [&freed](Sock* s) { ++freed; delete s; });
    r.reset(new Sock());
    d2x::check_eq(freed, D2X_YOUR_ANSWER, "reset 释放了旧对象一次");

    // 6. string 版: 用 == nullptr 判断空
    auto s = std::make_unique<std::string>("hi");
    d2x::check(*s == "hi", "*s == \"hi\"");
    s.reset();
    d2x::check(s == nullptr, "reset 之后为空");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
