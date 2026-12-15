// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/38-thread-raii/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/38-thread-raii/0.cpp
//
// 教学要点:
//   1. joinable 的 thread 析构会 terminate, 所以必须 join 或 detach。
//   2. move 之后源对象变成 unjoinable。
//   3. RAII 包装让「所有路径」都被覆盖, 包括异常路径。
//   4. 等待必须由析构函数体完成；成员后构造、先销毁，默认移动赋值被禁用。
//
// Exercise/练习: cpp11 | 38 - thread raii | 让 std::thread 在所有路径上可汇合
//
// Tips/提示:
// - `std::thread` 析构时若仍是 joinable 状态 → 直接调用 `std::terminate`
// - 所以必须保证「所有路径」上都 `join()` 或 `detach()`
// - 异常路径最容易被漏掉 —— 用 RAII 包装类在析构里处理, 是标准解法
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/thread/thread/~thread
//   - https://en.cppreference.com/w/cpp/thread/thread/joinable
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/38-thread-raii.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker thread-raii
//

import std;
import d2x;


// RAII 包装: 析构时自动 join(也可选择 detach)
class ThreadRAII {
public:
    enum class DtorAction { join, detach };

    ThreadRAII(std::thread&& t, DtorAction a)
        : action_(a), t_(std::move(t)) {}

    ~ThreadRAII() {
        if (t_.joinable()) {
            if (action_ == DtorAction::join) {
                t_.join();
            } else {
                t_.detach();
            }
        }
    }

    ThreadRAII(const ThreadRAII&) = delete;
    ThreadRAII& operator=(const ThreadRAII&) = delete;

    ThreadRAII(ThreadRAII&&) = default;
    ThreadRAII& operator=(ThreadRAII&&) = delete; // 默认赋值到 joinable 目标会 terminate

    std::thread& get() { return t_; }

private:
    DtorAction action_;
    std::thread t_;          // 后构造、先销毁；析构函数体中先完成 join/detach
};

int main() {
    static_assert(std::is_move_constructible_v<ThreadRAII>);
    static_assert(!std::is_move_assignable_v<ThreadRAII>);

    // 1. joinable 状态的判断
    {
        std::thread t([] {});
        d2x::check(t.joinable(), "刚创建的 thread 是 joinable");
        t.join();
        d2x::check(!t.joinable(), "join 之后变成 unjoinable");
    }

    // 2. 默认构造的 thread 不是 joinable
    {
        std::thread t;
        d2x::check(!t.joinable(), "默认构造的 thread 不是 joinable");
    }

    // 3. move 之后源对象变成 unjoinable
    {
        std::thread a([] {});
        std::thread b = std::move(a);
        d2x::check(!a.joinable(), "move 之后源对象 a 变成 unjoinable");
        d2x::check(b.joinable(), "move 之后目标对象 b 是 joinable");
        b.join();
    }

    // 4. RAII: 即使中途抛异常, 析构也会 join, 不会 terminate
    bool finished = false;
    try {
        ThreadRAII guard(std::thread([&finished] { finished = true; }),
                         ThreadRAII::DtorAction::join);
        throw std::runtime_error("interrupt");
    } catch (const std::runtime_error&) {
        // 异常在此被捕获, guard 已析构并完成 join
    }
    d2x::check(finished, "异常路径下线程仍被 join 并执行完毕");

    return 0;
}
