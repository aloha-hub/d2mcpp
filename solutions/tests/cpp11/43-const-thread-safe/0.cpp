// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/43-const-thread-safe/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/43-const-thread-safe/0.cpp
//
// 教学要点:
//   1. const 成员函数修改 mutable 成员时, 多线程下就是数据竞争。
//   2. 单个变量 -> std::atomic 足够。
//   3. 多个变量需作为整体同步 -> 必须用 mutex。
//
// Exercise/练习: cpp11 | 43 - const thread safety | 让 const 成员函数线程安全
//
// Tips/提示:
// - `const` 只说「逻辑上不改变对象」, **不保证线程安全**
// - 缓存类成员常被声明 `mutable`, 于是 const 函数里也会写它们 → 多线程下是数据竞争
// - 单个变量用 `std::atomic` 足够; **两个及以上变量需要作为整体同步时必须用 mutex**
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/member_functions
//   - https://en.cppreference.com/w/cpp/atomic/atomic
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/43-const-thread-safe.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker const-thread-safe
//

import std;
import d2x;


// 1. 不安全的版本: const 函数修改 mutable 缓存, 没有同步
class UnsafeCounter {
public:
    int value() const {
        ++calls_;        // 数据竞争: 多线程同时写 calls_
        return 42;
    }
    int calls() const { return calls_; }

private:
    mutable int calls_ = 0;
};

// 2. 安全版本之一: 用 std::atomic 保护单个变量
class AtomicCounter {
public:
    int value() const {
        ++calls_;        // 原子递增
        return 42;
    }
    int calls() const { return calls_; }

private:
    mutable std::atomic<int> calls_{0};
};

// 3. 安全版本之二: 多个缓存变量作为一个整体, 必须用 mutex
class CachedValue {
public:
    int magic() const {
        std::lock_guard<std::mutex> guard(m_);

        if (cache_valid_) {
            return cached_;
        }
        cached_ = 42;
        cache_valid_ = true;
        return cached_;
    }

private:
    mutable std::mutex m_;
    mutable int  cached_ = 0;
    mutable bool cache_valid_ = false;
};

int main() {

    // 1. atomic 版本: 多线程并发调用, 计数准确
    {
        AtomicCounter counter;

        std::vector<std::thread> threads;
        for (int i = 0; i < 4; ++i) {
            threads.emplace_back([&counter] {
                for (int j = 0; j < 1000; ++j) {
                    (void)counter.value();
                }
            });
        }
        for (auto& t : threads) { t.join(); }

        d2x::check_eq(counter.calls(), 4000,
                      "4 个线程各调用 1000 次, 共 4000 次");
    }

    // 2. mutex 版本: 缓存 + 标志作为一个整体同步
    {
        CachedValue cached;

        std::vector<std::thread> threads;
        std::vector<int> results(8, 0);
        for (int i = 0; i < 8; ++i) {
            threads.emplace_back([&cached, &results, i] {
                results[static_cast<std::size_t>(i)] = cached.magic();
            });
        }
        for (auto& t : threads) { t.join(); }

        bool all_ok = std::ranges::all_of(results, [](int v) { return v == 42; });
        d2x::check(all_ok, "8 个线程拿到的缓存值一致且正确");
    }

    // 3. const 的正确含义: 逻辑常量性, 不是线程安全承诺
    {
        UnsafeCounter c;
        (void)c.value();
        d2x::check_eq(c.calls(), 1, "单线程下 UnsafeCounter 也能工作");
        const UnsafeCounter& cref = c;
        d2x::check_eq(cref.calls(), 1,
                      "const 成员函数可以被 const 引用调用 —— const 只表达逻辑常量性");
    }

    return 0;
}
