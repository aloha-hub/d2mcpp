// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/27-smart-pointers/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/27-smart-pointers/1.cpp
//
// 教学要点:
//   1. shared_ptr 拷贝使计数 +1, reset 使计数 -1。
//   2. weak_ptr 不参与计数, 用于观察。
//   3. 最后一个 shared_ptr 释放后 weak_ptr 过期, lock() 返回空 —— 天然防悬空。

import std;
import d2x;


struct Node {
    std::string name;
    explicit Node(std::string n) : name(std::move(n)) {}
    ~Node() { std::cout << "destroy " << name << "\n"; }
};

int main() {

    auto a = std::make_shared<Node>("a");
    d2x::check_eq(a.use_count(), 1L, "a.use_count() == 1");

    auto b = a;
    d2x::check_eq(a.use_count(), 2L, "拷贝之后计数是 2");

    b.reset();
    d2x::check_eq(a.use_count(), 1L, "reset 之后计数回到 1");

    std::weak_ptr<Node> w = a;
    d2x::check_eq(a.use_count(), 1L, "weak_ptr 不影响引用计数");

    if (auto locked = w.lock()) {
        d2x::check(locked->name == "a", "lock() 拿到对象, name == \"a\"");
    } else {
        d2x::check(false, "lock() 拿到对象, name == \"a\"");
    }

    a.reset();
    d2x::check(w.expired(), "所有 shared_ptr 释放后 weak_ptr 过期");

    d2x::check(w.lock() == nullptr, "过期的 weak_ptr, lock() 返回空");

    auto c = std::make_shared<Node>("c");
    d2x::check_eq(c.use_count(), 1L, "make_shared 的引用计数为 1");

    return 0;
}
