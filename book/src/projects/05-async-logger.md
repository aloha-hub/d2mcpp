<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./05-async-logger.html
[English]: ../en/projects/05-async-logger.html

# 异步日志 - 有界队列、批量写入与背压

用 C++11 条件变量和 C++17 锁类型推导，把日志生产与输出分到不同线程。队列满时，调用者可以等待空间，也可以立刻收到 `full`。单个消费者按入队次序批量交付。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable/wait) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/05-async-logger.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/05-async-logger/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

若在队列锁内写慢设备，生产者会跟着阻塞。若无限接收，一次写入停顿就可能耗尽内存。先规定允许积压多少条，再决定满时怎样反馈。

## 一、基础用法和场景

**两组等待者。** 消费者等待数据，生产者等待空间，关闭可以结束两种等待。消费者把整批记录交换到局部容器，解锁、唤醒生产者，再调用输出函数。清空局部容器后才开始下一轮。

**两阶段结束。** `close` 只停止接收。所有者调用 `finish`，等待线程退出并接收输出异常。正常关闭排空已接收的记录。输出抛异常则停止处理，剩余记录可能丢失。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <functional>
#include <future>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using Batch = std::vector<std::string>;
enum class Status { accepted, full, closed };

class Logger {
    const std::size_t limit;
    std::function<void(const Batch&)> sink;
    std::mutex mutex;
    std::condition_variable data, space;
    Batch pending;
    bool closed = false;
    std::exception_ptr failure;
    std::thread worker;

    void run() {
        Batch batch;
        for (;;) {
            {
                std::unique_lock lock(mutex);
                data.wait(lock, [&] { return closed || !pending.empty(); });
                if (pending.empty()) return;
                batch.swap(pending);
            }
            space.notify_all();
            try {
                sink(batch);
            } catch (...) {
                failure = std::current_exception();
                close();
                return;
            }
            batch.clear();
        }
    }
public:
    Logger(std::size_t n, std::function<void(const Batch&)> output)
        : limit(n), sink(std::move(output)) {
        if (!n) throw std::invalid_argument("zero capacity");
        worker = std::thread([this] { run(); });
    }
    Status log(std::string line, bool wait = true) {
        {
            std::unique_lock lock(mutex);
            if (wait)
                space.wait(lock, [&] { return closed || pending.size() < limit; });
            if (closed) return Status::closed;
            if (pending.size() == limit) return Status::full;
            pending.push_back(std::move(line));
        }
        data.notify_one();
        return Status::accepted;
    }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        data.notify_all();
        space.notify_all();
    }
    void finish() {
        close();
        if (worker.joinable()) worker.join();
        if (failure) std::rethrow_exception(failure);
    }
    ~Logger() {
        close();
        if (worker.joinable()) worker.join();
    }
};

bool run_case() {
    std::vector<Batch> batches;
    std::promise<void> entered, release;
    auto gate = release.get_future();
    Logger logger(2, [&](const Batch& batch) {
        if (batches.empty()) {
            entered.set_value();
            gate.wait();
        }
        batches.push_back(batch);
    });
    struct ReleaseGate {
        std::promise<void>& signal;
        ~ReleaseGate() { signal.set_value(); }
    };
    {
        ReleaseGate guard{release};
        if (logger.log("A") != Status::accepted) return false;
        entered.get_future().wait();
        if (logger.log("B") != Status::accepted || logger.log("C") != Status::accepted
            || logger.log("D", false) != Status::full) return false;
        auto waiting = std::async(std::launch::async, [&] { return logger.log("E"); });
        logger.close();
        if (waiting.get() != Status::closed || logger.log("F") != Status::closed)
            return false;
    }
    logger.finish();
    if (batches != std::vector<Batch>{{"A"}, {"B", "C"}})
        return false;

    Logger broken(1, [](const Batch&) { throw std::runtime_error("write failed"); });
    broken.log("X");
    try { broken.finish(); }
    catch (const std::runtime_error&) { return broken.log("Y") == Status::closed; }
    return false;
}

int main() { return !run_case(); }
```

**推演结果**

测试让输出函数先接手 A 并停下，队列于是能精确容纳 B、C。D 选择不等待并得到 `full`，等待空间的 E 和关闭后到达的 F 都得到 `closed`。放行后只有两批，分别为 A 和 B、C。另一个输出函数抛异常，`finish` 把错误交还调用方。

## 二、真实案例 - MSVC STL `<vector>`

[vector · L1832-L1837](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/vector#L1832-L1837) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    _CONSTEXPR20 void swap(vector& _Right) noexcept /* strengthened */ {
        if (this != _STD addressof(_Right)) {
            _Pocs(_Getal(), _Right._Getal());
            _Mypair._Myval2._Swap_val(_Right._Mypair._Myval2);
        }
    }
```

`vector::swap` 交换容器内部状态。两个批次均使用默认分配器，互换无需逐条复制字符串。锁内工作量不随待交付的批次长度线性增加。

## 三、注意事项

容量只限制排队条数，另有一批正在写入，字符串字节数和阻塞调用者的副本还需另算。输出函数不得保留批次引用、阻塞式回写本日志或等待自身退出。先结束外部调用再析构。析构只等待，需观测错误时显式调用 `finish`。

## 四、练习代码

- 0 - [交换待写批次，补齐空间等待条件和关闭时的生产者广播。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/05-async-logger/0.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/05-async-logger/0.cpp`

```bash
d2x checker projects-05-async-logger-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

回看[有界队列](../concurrency/05-lock-based-queue.md)。扩展题是用 C++11 `wait_until` 支持有期限的背压，区分超时、关闭和成功三种结果。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
