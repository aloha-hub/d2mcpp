// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/40-promise-future/0.cpp
//
// Exercise/练习: cpp11 | 40 - promise future | 用 void future 做一次性事件通信
//
// Tips/提示:
// - 条件变量方案需要额外的 mutex, 且可能丢失通知(检测方先 notify, 反应方后 wait)
// - 轮询 flag 不阻塞, 会空转烧 CPU
// - `std::promise<void>` + `std::future<void>`: 无需 mutex、不丢通知、真正阻塞
// - 要发给多个线程时, 用 `share()` 得到 `shared_future`, 每个线程按值捕获自己的副本
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/thread/promise
//   - https://en.cppreference.com/w/cpp/thread/future/share
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/40-promise-future.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker promise-future
//

import std;
import d2x;


int main() {

    // 1. 单次事件通信: 反应线程等 future, 检测方 set_value
    {
        std::promise<void> p;
        auto fut = p.get_future();

        bool reacted = false;
        std::thread reactor([&reacted, f = std::move(fut)]() mutable {
            f.wait();                 // 阻塞直到 set_value
            reacted = true;
        });

        d2x::check(!reacted, "set_value 之前反应线程还没继续");

        p.set_value();                // 通知
        reactor.join();

        d2x::check(reacted, "set_value 之后反应线程继续执行");
    }

    // 2. 不丢通知: 先 set_value, 后 wait —— 仍然立刻返回
    {
        std::promise<void> p;
        auto fut = p.get_future();

        p.set_value();                // 先通知

        auto st = fut.wait_for(std::chrono::milliseconds(0));
        d2x::check(st == std::future_status::ready,
                   "先 set_value 再 wait: 状态立即就是 ready(不会丢通知)");
    }

    // 3. 一对多: share() 之后每个线程持有自己的副本
    {
        std::promise<void> p;
        auto sf = p.get_future().share();   // shared_future<void>

        std::atomic<int> ready_count{0};
        std::vector<std::thread> workers;

        for (int i = 0; i < 3; ++i) {
            workers.emplace_back([sf, &ready_count] {
                sf.wait();                  // 每个线程都等同一个事件
                ++ready_count;
            });
        }

        d2x::check_eq(ready_count.load(), 0, "set_value 之前没有线程继续");

        p.set_value();
        for (auto& t : workers) { t.join(); }

        d2x::check_eq(ready_count.load(), D2X_YOUR_ANSWER,
                      "set_value 之后有多少个线程继续执行?");
    }

    // 4. promise 只能 set_value 一次
    {
        std::promise<int> p;
        auto fut = p.get_future();
        p.set_value(42);
        d2x::check_eq(fut.get(), 42, "promise<int> 传值");
        // p.set_value(43);   // 抛 std::future_error
    }

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
