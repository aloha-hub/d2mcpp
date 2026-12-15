// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/27-smart-pointers/1.cpp
//
// Exercise/练习: cpp11 | 27 - smart pointers | 共享所有权与 weak_ptr
//
// Tips/提示:
// - `shared_ptr<T>` 用引用计数共享所有权: 最后一个持有者销毁时才释放对象
// - `weak_ptr<T>` 不增加引用计数, 用来「观察」对象; `lock()` 拿到 shared_ptr, 已销毁则返回空
// - 用 `shared_ptr` 构造 `weak_ptr` 之后, 若所有 shared_ptr 都销毁, weak_ptr 就会过期 ——
//   这正是它防止悬空指针的机制
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/memory/shared_ptr
//   - https://en.cppreference.com/w/cpp/memory/weak_ptr
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/27-smart-pointers.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker smart-pointers-1
//

import std;
import d2x;


struct Node {
    std::string name;
    explicit Node(std::string n) : name(std::move(n)) {}
    ~Node() { std::cout << "destroy " << name << "\n"; }
};

int main() {

    // 1. 共享所有权: 引用计数随拷贝/销毁变化
    auto a = std::make_shared<Node>("a");
    d2x::check_eq(a.use_count(), 1L, "a.use_count() == 1");

    auto b = a;                    // 拷贝: 计数 +1
    d2x::check_eq(a.use_count(), D2X_YOUR_ANSWER, "拷贝之后计数应该是几?");

    b.reset();                     // 释放一份
    d2x::check_eq(a.use_count(), 1L, "reset 之后计数回到 1");

    // 2. weak_ptr 不增加计数
    std::weak_ptr<Node> w = a;
    d2x::check_eq(a.use_count(), 1L, "weak_ptr 不影响引用计数");

    // 3. 对象仍活着时, lock() 能拿到 shared_ptr
    if (auto locked = w.lock()) {
        d2x::check(locked->name == "a", "lock() 拿到对象, name == \"a\"");
    } else {
        d2x::check(false, "lock() 拿到对象, name == \"a\"");
    }

    // 4. 释放最后一个 shared_ptr 后, weak_ptr 过期
    a.reset();
    d2x::check(w.expired(), "所有 shared_ptr 释放后 weak_ptr 过期");

    // 5. 过期之后 lock() 返回空 —— 这就是「不悬空」的保证
    d2x::check(D2X_YOUR_ANSWER, "过期的 weak_ptr, lock() 应该返回什么?");

    // 6. make_shared 只分配一次, 比 shared_ptr(new T) 更高效
    auto c = std::make_shared<Node>("c");
    d2x::check_eq(c.use_count(), 1L, "make_shared 的引用计数为 1");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
