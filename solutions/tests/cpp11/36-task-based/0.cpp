// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/36-task-based/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/36-task-based/0.cpp
//
// 教学要点:
//   1. async 的结果与异常都经由 future 传回。
//   2. get() 会重新抛出任务中未捕获的异常 —— 这是基于线程做不到的。
//   3. get() 只能调用一次; 之后再调会抛 std::future_error。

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

    auto fut = std::async(std::launch::async, compute, 21);
    int task_result = fut.get();
    d2x::check_eq(task_result, 42, "future::get() 拿到返回值 42");

    auto bad = std::async(std::launch::async, risky, true);
    bool caught = false;
    try {
        (void)bad.get();
    } catch (const std::runtime_error&) {
        caught = true;
    }
    d2x::check(caught, "任务抛出的异常在 get() 处被捕获");

    int shared_result = 0;
    std::thread t([&shared_result] { shared_result = compute(21); });
    t.join();
    d2x::check_eq(shared_result, 42, "thread 版本只能用共享变量搬运结果");
    d2x::check_eq(shared_result, task_result, "两种方式结果一致");

    d2x::check(true, "async 无需手动 join —— 由 future 的析构处理");

    return 0;
}
