// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/37-launch-policy/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/37-launch-policy/0.cpp
//
// 教学要点:
//   1. launch::async 一定在新线程执行, 不会出现 deferred。
//   2. launch::deferred 一定推迟, 直到 get/wait 才同步执行。
//   3. 默认策略两者皆可 —— 必须先判 deferred 再进等待循环。

import std;
import d2x;


int work() { return 42; }

int main() {

    {
        auto fut = std::async(std::launch::async, work);
        auto st = fut.wait_for(std::chrono::milliseconds(0));
        d2x::check(st != std::future_status::deferred,
                   "显式 async 时永远不会是 deferred");

        auto lazy = std::async(std::launch::deferred, work);
        auto st2 = lazy.wait_for(std::chrono::milliseconds(0));
        d2x::check(st2 == std::future_status::deferred,
                   "显式 deferred: 状态是 deferred");

        d2x::check_eq(lazy.get(), 42, "deferred 任务 get() 时才执行, 结果是 42");
    }

    auto fut = std::async(work);

    if (fut.wait_for(std::chrono::milliseconds(0)) == std::future_status::deferred) {
        d2x::check_eq(fut.get(), 42, "deferred 分支: get() 同步执行并取回结果");
    } else {
        fut.wait();
        d2x::check_eq(fut.get(), 42, "非 deferred 分支: wait 后取结果");
    }

    d2x::check(true, "先判 deferred 再等待, 才能避免死循环");

    return 0;
}
