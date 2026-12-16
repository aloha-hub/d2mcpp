# 无锁入门：SPSC 环形队列

[English](../en/concurrency/06-lock-free-spsc.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 7 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 7 章涉及无锁栈、队列和内存回收。这里从一个限制更明确的结构入门：固定整数槽位、恰好一个生产者和一个消费者。它不分配或释放节点，便于先证明数据发布和槽位复用。

## 算法的边界

SPSC 不能用于两个生产者或两个消费者。预留一个空槽区分满和空，因此 Slots 个槽位的可用容量是 Slots−1。try 操作遇到满/空立即返回 false；调用方可以选择重试或处理背压，不等于“总能成功”。

无锁要求系统整体持续取得进展，无等待进一步要求每个操作有有界步数；自旋锁仍依赖持锁线程释放锁，因此不是 lock-free 算法。下面 try 操作的步骤有界，但完整实现的进展保证还取决于 `atomic<size_t>` 是否真正无锁。标准不保证所有这类原子都无锁，需查询 is_lock_free；调用方的重试循环本身也没有完成时限。

## 两条同步关系缺一不可

1. 生产者写槽位，再 release 发布 write 索引；消费者 acquire 观察索引后才能读取。
2. 消费者读完槽位，再 release 发布 read 索引；生产者 acquire 观察可复用位置后才能覆盖。

第二条很容易遗漏：仅保证新数据可见，还不足以保证旧数据已经读完。各自拥有的索引用 relaxed 读取，对方索引用 acquire 读取。数组元素为普通 int，其安全性来自协议，而不是来自“索引是原子的”这个事实本身。

## 学习范围之外仍需解决的问题

本例通过固定存储避开动态节点的释放问题。推广成链表结构后，CAS 成功不代表旧节点可以立即 delete：另一个线程可能仍持有旧指针。还需处理 ABA、hazard pointer/epoch/引用计数等回收方案和分配器的进展保证。不能只把 next 改成 atomic 就把基于锁的链表变成安全的无锁容器。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <atomic>
#include <array>
#include <thread>

template<std::size_t Slots>
class SpscRing {
    static_assert(Slots >= 2, "one slot is reserved");
    std::array<int, Slots> data_{};
    std::atomic<std::size_t> read_{0}, write_{0};
public:
    bool try_push(int value) { // exactly one producer
        const auto write = write_.load(std::memory_order_relaxed);
        const auto next = (write + 1) % Slots;
        if (next == read_.load(std::memory_order_acquire)) return false;
        data_[write] = value;
        write_.store(next, std::memory_order_release);
        return true;
    }
    bool try_pop(int& value) { // exactly one consumer
        const auto read = read_.load(std::memory_order_relaxed);
        if (read == write_.load(std::memory_order_acquire)) return false;
        value = data_[read];
        read_.store((read + 1) % Slots, std::memory_order_release);
        return true;
    }
    bool indices_are_lock_free() const {
        return read_.is_lock_free() && write_.is_lock_free();
    }
};

bool run_case() {
    SpscRing<3> boundary; // usable capacity is two
    int value = 0;
    if (boundary.try_pop(value) || !boundary.try_push(7) ||
        !boundary.try_push(9) || boundary.try_push(11)) return false;
    if (!boundary.try_pop(value) || value != 7 || !boundary.try_push(11)) return false;
    if (!boundary.try_pop(value) || value != 9 ||
        !boundary.try_pop(value) || value != 11 || boundary.try_pop(value)) return false;
    SpscRing<8> queue;
    bool ordered = true;
    std::thread consumer([&] {
        for (int i = 0; i < 5000; ++i) {
            int item = 0;
            while (!queue.try_pop(item)) std::this_thread::yield();
            if (item != i) ordered = false;
        }
    });
    for (int i = 0; i < 5000; ++i)
        while (!queue.try_push(i)) std::this_thread::yield();
    consumer.join();
    return ordered;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/06-lock-free-spsc/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 06-lock-free-spsc
d2x checker concurrency-06-lock-free-spsc-0
mcpp test -p solutions concurrency/06-lock-free-spsc
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
