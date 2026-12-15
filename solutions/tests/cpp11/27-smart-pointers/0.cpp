// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/27-smart-pointers/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/27-smart-pointers/0.cpp
//
// 教学要点:
//   1. unique_ptr 表达独占所有权: 只可移动。
//   2. 移动后源指针为空。
//   3. 作用域结束、reset 都会调用删除器释放资源。

import std;
import d2x;


struct Base {
    virtual ~Base() = default;
    virtual std::string name() const { return "Base"; }
};

struct Sock : Base {
    std::string name() const override { return "Sock"; }
};

std::unique_ptr<Base> make_sock() {
    return std::unique_ptr<Base>(new Sock());
}

int main() {

    auto p = make_sock();
    d2x::check(p->name() == "Sock", "p->name() == \"Sock\"");
    d2x::check(static_cast<bool>(p), "p 非空");

    static_assert(!std::is_copy_constructible_v<std::unique_ptr<int>>,
                  "unique_ptr 不可拷贝");
    static_assert(std::is_move_constructible_v<std::unique_ptr<int>>,
                  "unique_ptr 可移动");

    auto q = std::move(p);
    d2x::check(p == nullptr, "移动后源指针为空");
    d2x::check(q->name() == "Sock", "q 接管了所有权");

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

    freed = 0;
    auto r = std::unique_ptr<Sock, std::function<void(Sock*)>>(
        new Sock(), [&freed](Sock* s) { ++freed; delete s; });
    r.reset(new Sock());
    d2x::check_eq(freed, 1, "reset 释放了旧对象一次");

    auto s = std::make_unique<std::string>("hi");
    d2x::check(*s == "hi", "*s == \"hi\"");
    s.reset();
    d2x::check(s == nullptr, "reset 之后为空");

    return 0;
}
