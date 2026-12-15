// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/41-atomic-vs-volatile/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/41-atomic-vs-volatile/0.cpp
//
// 教学要点:
//   1. atomic 的 ++ 是原子的, 并发自增不丢更新。
//   2. atomic 提供 fetch_add / compare_exchange_strong 等 RMW 原语。
//   3. volatile 只禁止优化, 不提供原子性与顺序保证。
//   4. 用 atomic 的 store/load 可以建立「先备数据再置标志」的顺序。
//
// Exercise/练习: cpp11 | 41 - atomic vs volatile | 并发用 atomic, 特殊内存才用 volatile
//
// Tips/提示:
// - `std::atomic` 保证操作**原子**且限制**重排序**; `volatile` 只阻止编译器优化掉访问
// - `volatile` **不提供任何并发保证** —— 多线程读写 volatile 变量是数据竞争
// - `++` 在并发下: atomic 结果准确; volatile 会丢失更新(读-改-写不原子)
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/atomic/atomic
//   - https://en.cppreference.com/w/cpp/language/cv
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/41-atomic-vs-volatile.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker atomic-vs-volatile
//

import std;
import d2x;


int main() {

    // 1. atomic 的读-改-写是原子的
    {
        std::atomic<int> ai{0};

        std::thread t1([&ai] { for (int i = 0; i < 1000; ++i) { ++ai; } });
        std::thread t2([&ai] { for (int i = 0; i < 1000; ++i) { ++ai; } });
        t1.join();
        t2.join();

        d2x::check_eq(ai.load(), 2000,
                      "atomic 最终值为 2000");
    }

    // 2. atomic 的赋值与读取也是原子的
    {
        std::atomic<int> ai{0};
        ai = 10;
        d2x::check_eq(ai.load(), 10, "atomic 赋值后读取为 10");

        ai.fetch_add(5);
        d2x::check_eq(ai.load(), 15, "fetch_add(5) 之后为 15");

        int expected = 15;
        bool ok = ai.compare_exchange_strong(expected, 20);
        d2x::check(ok, "compare_exchange_strong 成功时返回 true");
        d2x::check_eq(ai.load(), 20, "CAS 之后为 20");
    }

    // 3. volatile 不是并发原语: 它只是「每次都真的去内存读写」
    {
        volatile int vi = 0;
        vi = 10;
        int read_back = vi;      // 先读进普通变量再比较(volatile 无法被格式化)
        d2x::check_eq(read_back, 10,
                      "volatile 变量读写正常, 但不提供原子性");
    }

    // 4. 关键: volatile 的复合操作不是原子的 —— 用 atomic 的 RMW 替代
    {
        std::atomic<int> counter{0};
        // 用 fetch_add 而不是 ++, 语义更明确(返回旧值)
        int old = counter.fetch_add(1);
        d2x::check_eq(old, 0, "fetch_add 返回自增前的旧值");
        d2x::check_eq(counter.load(), 1, "fetch_add 之后为 1");
    }

    // 5. 用 atomic 实现「先准备好数据, 再置标志」的顺序保证
    {
        std::atomic<bool> ready{false};
        int data = 0;

        std::thread producer([&data, &ready] {
            data = 42;                  // 先准备数据
            ready.store(true);          // 再置标志(不会与上一步重排)
        });
        std::thread consumer([&data, &ready] {
            while (!ready.load()) { }   // 等标志
            d2x::check_eq(data, 42,
                          "标志为真时数据一定已就绪, 值为 42");
        });

        producer.join();
        consumer.join();
    }

    return 0;
}
