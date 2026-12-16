# 并发测试、逻辑竞争与调试

[English](../en/concurrency/10-testing-debugging.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 11 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 11 章强调代码审查、可测试性设计和调度控制。并发正确性至少有两层：没有数据竞争，以及满足业务操作的整体语义。

## 安全复现一次丢失更新

Counter 的每个 read/write 都加锁，所以不存在对 value 的数据竞争。但是 `read()+1` 再 write 不是一个事务。测试用 promise 固定顺序：子线程先读到 0，主线程完成加一写成 1，子线程再把旧快照加一写回 1。两个“加一”最终只加了一次。

这里期望 1 是为了验证反例已被确定性复现，不是接受错误行为。修复是把读改写放入同一个 increment 临界区；第二部分验证两个线程各加 1000 次得到 2000。

不使用 sleep 猜测另一个线程是否到达某行，不运行未定义行为来“观察坏结果”。future/promise 控制事件发生的顺序，不要求操作系统在几毫秒内完成调度。

## 测试矩阵与工具边界

容器需要覆盖空、满、单元素、环绕、并发 push/pop、多生产者/消费者、关闭后拒绝、关闭后排空和异常路径。线程池还要覆盖构造失败清理、任务异常、零线程、排空与重复关闭。正常运行通过仍不能证明所有调度下都正确，内存序和生命周期还需要逐项推理。

ThreadSanitizer 可发现执行路径中的许多数据竞争，但不保证发现这种每次访问都加锁的逻辑竞争，也不能替代 ABA/内存回收证明。AddressSanitizer 适合检查部分生命周期和越界错误；两种 sanitizer 通常应分别构建运行。增加重复次数和不同架构能增加覆盖，不能给出穷尽证明。

## 在本地运行工具

本模块文档代码使用标准头文件，便于复制成独立翻译单元后用支持的编译器加 `-pthread -g -O1 -fsanitize=thread` 运行。课程练习使用 import std/import d2x，不能把这两个 import 原样交给没有相应模块构建配置的系统编译器。

仓库文档检查提供全章的超时保护；队列/池的退出测试不应依赖无限等待。TSan 的可用性依赖宿主平台和运行库，普通检查通过不能宣称 sanitizer 也已通过。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <thread>
#include <future>

class Counter {
    std::mutex mutex_;
    int value_ = 0;
public:
    int read() {
        std::lock_guard<std::mutex> lock(mutex_);
        return value_;
    }
    void write(int value) {
        std::lock_guard<std::mutex> lock(mutex_);
        value_ = value;
    }
    void increment() {
        std::lock_guard<std::mutex> lock(mutex_);
        ++value_;
    }
};

bool run_case() {
    Counter split;
    std::promise<void> snapshot_ready, allow_write;
    auto ready = snapshot_ready.get_future();
    auto proceed = allow_write.get_future();
    std::thread worker([&] {
        const int snapshot = split.read();
        snapshot_ready.set_value();
        proceed.wait();
        split.write(snapshot + 1);
    });
    ready.wait();
    split.write(split.read() + 1);
    allow_write.set_value();
    worker.join();
    if (split.read() != 1) return false; // deterministic lost update, no data race

    Counter combined;
    std::thread other([&] {
        for (int i = 0; i < 1000; ++i) combined.increment();
    });
    for (int i = 0; i < 1000; ++i) combined.increment();
    other.join();
    return combined.read() == 2000;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/10-testing-debugging/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 10-testing-debugging
d2x checker concurrency-10-testing-debugging-0
mcpp test -p solutions concurrency/10-testing-debugging
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
