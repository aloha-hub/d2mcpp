// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/36-task-based/0.cpp
//
// Exercise/练习: cpp11 | 36 - task based | 优先基于任务而非基于线程
//
// Tips/提示:
// - `std::thread` 不能把结果带回来, 也没有异常传播 —— 任务抛异常会直接 terminate
// - `std::async` 返回 `std::future`, 用 `get()` 取结果, 任务里的异常会在 `get()` 处重新抛出
// - 用 `async` 时线程的创建由标准库管理, 不会因为线程资源耗尽而抛 `std::system_error`
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/thread/async
//   - https://en.cppreference.com/w/cpp/thread/future
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/36-task-based.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker task-based
//

import std;
import d2x;


int compute(int x) {
    return x * 2;
}

int risky(bool should_throw) {
    if (should_throw) {
        throw std::runtime_error("boom");
    }
    return 7;
}

int main() {

    // 1. 基于任务: 结果由 future 带回
    auto fut = std::async(std::launch::async, compute, 21);
    int task_result = fut.get();       // get() 只能调用一次
    d2x::check_eq(task_result, 42, "future::get() 拿到返回值 42");

    // 2. 关键优势: 任务里的异常经 future 传回调用方, 不会 terminate
    auto bad = std::async(std::launch::async, risky, true);
    bool caught = false;
    try {
        D2X_YOUR_ANSWER;        // 提示: 怎么让 future 把异常重新抛出?
    } catch (const std::runtime_error&) {
        caught = true;
    }
    d2x::check(caught, "任务抛出的异常在 get() 处被捕获");

    // 3. 基于线程则拿不到返回值 —— 只能用共享变量手工搬运
    int shared_result = 0;
    std::thread t([&shared_result] { shared_result = compute(21); });
    t.join();                   // 必须 join, 否则 std::thread 析构会 terminate
    d2x::check_eq(shared_result, 42, "thread 版本只能用共享变量搬运结果");
    d2x::check_eq(shared_result, task_result, "两种方式结果一致");

    // 4. async 的线程管理交给库: 不需要自己 join
    d2x::check(true, "async 无需手动 join —— 由 future 的析构处理");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
