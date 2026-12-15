// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/37-launch-policy/0.cpp
//
// Exercise/练习: cpp11 | 37 - launch policy | 异步为必须时指定 std::launch::async
//
// Tips/提示:
// - `std::async` 的**默认**策略是 `async | deferred`, 即「可能异步, 也可能推迟」
// - `deferred` 意味着任务可能**永远不执行**, 直到你调 `get` / `wait`
// - 因此 `wait_for` 轮询循环在 deferred 下会死循环: 状态永远是 `deferred`, 不会是 `ready`
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/thread/async
//   - https://en.cppreference.com/w/cpp/thread/future/wait_for
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/37-launch-policy.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker launch-policy
//

import std;
import d2x;


int work() { return 42; }

int main() {

    // 1. 显式 async: 一定在新线程执行, 结果就是 ready
    {
        auto fut = std::async(std::launch::async, work);
        auto st = fut.wait_for(std::chrono::milliseconds(0));
        d2x::check(st == std::future_status::ready || st == std::future_status::timeout,
                   "显式 async: 状态只可能是 ready 或 timeout");
        d2x::check(st != std::future_status::deferred,
                   "显式 async 时永远不会是 deferred");

        // 2. 显式 deferred: 一定推迟, 状态是 deferred
        auto lazy = std::async(std::launch::deferred, work);
        auto st2 = lazy.wait_for(std::chrono::milliseconds(0));
        d2x::check(st2 == std::future_status::deferred,
                   "显式 deferred: 状态是 deferred");

        // 3. 推迟的任务只在 get/wait 时才真正执行
        d2x::check_eq(lazy.get(), D2X_YOUR_ANSWER, "deferred 任务 get() 后才执行, 结果是多少?");
    }

    // 4. 正确写法: 先判断是否 deferred, 再决定如何等待
    auto fut = std::async(work);      // 默认策略: 可能 deferred

    if (fut.wait_for(std::chrono::milliseconds(0)) == std::future_status::deferred) {
        // 推迟执行: 用 get() 同步执行它
        d2x::check_eq(fut.get(), 42, "deferred 分支: get() 同步执行并取回结果");
    } else {
        fut.wait();
        d2x::check_eq(fut.get(), 42, "非 deferred 分支: wait 后取结果");
    }

    d2x::check(true, "先判 deferred 再等待, 才能避免死循环");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
