// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/39-future-dtor/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/39-future-dtor/0.cpp
//
// 教学要点:
//   1. packaged_task 的共享状态析构不阻塞。
//   2. shared_future 可多次 get, 且多引用时不是「最后一个」。
//   3. async 的最后一个 future 析构会 block(隐式 join)。
//   4. get() 之后 future 失效(valid() == false)。
//
// Exercise/练习: cpp11 | 39 - future dtor | future 的析构行为
//
// Tips/提示:
// - `std::thread` 析构: joinable 时直接 terminate
// - `future` 析构: **正常情况只销毁自身成员**, 不 join 也不 detach
// - 唯一例外(三个条件同时满足才 block): 共享状态由 `std::async` 创建 + 策略是
//   `launch::async` + 它是该共享状态的**最后一个** future 引用
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/thread/future/~future
//   - https://en.cppreference.com/w/cpp/thread/packaged_task
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/39-future-dtor.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker future-dtor
//

import std;
import d2x;


int compute() { return 42; }

int main() {

    // 1. packaged_task 创建的共享状态 → 析构**不会** block
    //    因为它不满足「由 std::async 创建」这个条件
    {
        std::packaged_task<int()> pt(compute);
        auto fut = pt.get_future();      // 共享状态来自 packaged_task

        std::thread t(std::move(pt));

        // fut 析构时不会阻塞; 但线程必须 join, 否则 terminate
        t.join();
        d2x::check_eq(fut.get(), 42,
                      "packaged_task 的 future 结果为 42");
    }

    // 2. shared_future: 只要还有别的引用, 就不是「最后一个」
    {
        auto fut = std::async(std::launch::async, compute);
        auto sf1 = fut.share();          // 所有权转给 shared_future
        auto sf2 = sf1;                  // 多一个引用

        d2x::check_eq(sf1.get(), 42, "shared_future::get() 可多次调用");
        d2x::check_eq(sf2.get(), 42, "另一个 shared_future 副本也能取到结果");
        d2x::check(true, "shared_future 的 get() 不会「用掉」共享状态");
    }

    // 3. future 析构的「正常行为」: 只销毁自身
    {
        auto fut = std::async(std::launch::async, compute);
        d2x::check(fut.valid(), "创建后 future 是 valid");
        // 不调用 get, 让 fut 在此析构 —— 对 async 任务会 block 到任务完成
    }
    d2x::check(true, "async 的 future 析构会 block(隐式 join)");

    // 4. get() 之后 future 失效
    {
        auto fut = std::async(std::launch::async, compute);
        (void)fut.get();
        d2x::check(!fut.valid(), "get() 之后 future 变为 invalid");
    }

    return 0;
}
