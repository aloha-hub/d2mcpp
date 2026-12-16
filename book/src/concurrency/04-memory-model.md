# 内存模型与原子操作

[English](../en/concurrency/04-memory-model.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 5 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 5 章是无锁结构的前置知识。内存模型约束编译器和硬件允许产生的可观察行为，不能仅用“CPU 实际按什么顺序运行”解释可移植代码。

## 先区分三个概念

| 概念 | 本章中的含义 |
| --- | --- |
| sequenced-before | 同一线程内有顺序关系的求值 |
| synchronizes-with | 例如读取到对应 release 值的 acquire 操作建立的同步关系 |
| happens-before | 本例通过线程内顺序和跨线程同步串起来的先发生关系 |

两个线程的冲突访问中至少有一个是非原子访问，且没有 happens-before 顺序、也没有其他标准规定的保护时，就可能构成数据竞争，程序行为未定义。测试偶尔读到正确值不能消除这个问题。

## 发布普通数据

本例中只有一个发布者，且 ready 一旦为真就不再复位。消费者读到 release store 写出的 true 后，之前的 payload 写入 happens-before 后续读取，故 payload 不必也是原子变量。这里刻意在 join 前读取，避免让 join 掩盖发布协议错误。

```text
写 payload → store(release) → load(acquire) 读到 true → 读 payload
```

relaxed 计数器只统计次数，不承担发布 payload 的任务。relaxed 提供原子性和该原子对象的修改顺序，不为其他普通对象自动建立跨线程同步。volatile 也不提供线程间同步。

## 不要机械地削弱内存序

默认 seq_cst 通常更容易推理，但仍不保证多个原子操作组成事务。acquire 必须确实读到相应 release 或适用的 release sequence，不能因为代码里分别出现这两个单词就认定同步成立。

CAS 失败会把实际值写回 expected；weak 还可虚假失败，通常要循环。失败序不能是 release/acq_rel，且有版本相关约束，初学时优先用默认序，再在有证明和测量后优化。C++20 调整了 release sequence 的定义；不要把旧版“同一线程的后续普通 store”规则直接推广到新标准。spin/yield 不保证公平或限定完成时间。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <thread>

bool run_case() {
    int payload = 0;
    std::atomic<bool> ready{false};
    std::atomic<int> statistics{0};
    std::thread producer([&] {
        payload = 42;
        statistics.fetch_add(1, std::memory_order_relaxed);
        ready.store(true, std::memory_order_release);
    });
    while (!ready.load(std::memory_order_acquire)) std::this_thread::yield();
    const int observed = payload; // publication, before join
    producer.join();
    return observed == 42 && statistics.load(std::memory_order_relaxed) == 1;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/04-memory-model/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 04-memory-model
d2x checker concurrency-04-memory-model-0
mcpp test -p solutions concurrency/04-memory-model
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
