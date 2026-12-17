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

## 进阶实验 · 用队列标记实现 flush

消费者刚取走一整批，队列就空了，但输出函数可能还在写第一条。调用方想知道“到这一刻为止的日志是否已经交付”，又不想关闭日志器。把一次 `flush` 表示成队列里带 `promise<void>` 的标记，与普通记录共用先入先出顺序。消费者处理到这个标记时，排在它前面的每次写入都已有结论。

### 在纸上移动队首

为了逐步观察结果，本例让同一线程交替扮演生产者与消费者。`step` 只取一个元素。前面的输出一旦失败，记住第一个异常，跳过后续文本，继续处理每一个标记。

| 取出的元素 | 已写出的内容 | 本步完成的 future |
|---|---|---|
| 空前缀的标记 | 空 | empty 成功 |
| A | A | 无 |
| 第一个标记 | A | first 成功 |
| B，写入抛异常 | A | 无 |
| 第二个标记 | A | second 得到异常 |
| C 和第三个标记，分两步 | A | third 得到相同异常 |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <chrono>
#include <exception>
#include <future>
#include <queue>
#include <string>
#include <utility>
#include <variant>

struct WriteError {};
class Stream {
    using Marker = std::promise<void>;
    using Item = std::variant<std::string, Marker>;
    std::queue<Item> items;
    std::exception_ptr failure;
public:
    void log(std::string s) { items.emplace(std::move(s)); }

    std::future<void> flush() {
        Marker ack;
        auto result = ack.get_future();
        items.emplace(std::move(ack));
        return result;
    }

    template<class Sink>
    bool step(Sink& write) {  // process one item in FIFO order
        if (items.empty()) return false;
        auto item = std::move(items.front());
        items.pop();
        if (auto ack = std::get_if<Marker>(&item)) {
            if (failure) ack->set_exception(failure);
            else ack->set_value();
        } else if (!failure) {
            try { write(std::get<std::string>(item)); }
            catch (...) { failure = std::current_exception(); }
        }
        return true;
    }
};

bool run_case() {
    auto ready = [](std::future<void>& f) {
        return f.wait_for(std::chrono::seconds{0}) == std::future_status::ready;
    };
    std::string output;
    auto write = [&](const std::string& line) {
        if (line == "B") throw WriteError{};
        output += line;
    };
    Stream stream;
    auto empty = stream.flush();
    stream.log("A");
    auto first = stream.flush();
    stream.log("B");
    auto second = stream.flush();
    stream.log("C");
    auto third = stream.flush();

    if (!stream.step(write) || !ready(empty) || !output.empty()) return false;
    empty.get();
    if (!stream.step(write) || output != "A" || ready(first)) return false;
    if (!stream.step(write) || !ready(first) || ready(second)) return false;
    while (stream.step(write)) {}
    first.get();  // B failed later
    auto failed = [&](std::future<void>& f) {
        if (!ready(f)) return false;
        try { f.get(); }
        catch (const WriteError&) { return true; }
        return false;
    };
    return failed(second) && failed(third) && output == "A";
}

int main() { return !run_case(); }
```

**为什么故意推迟 `first.get()`？** 直到 B 失败以后才取出第一个结果，它仍须成功。若所有请求只共用一个“最近错误”变量，先前的成功就可能被后来发生的错误覆盖。若在 B 失败时直接退出，剩余标记也收不到最初的写入异常。

移回并发日志器时，标记与日志必须在同一把锁下入队，消费者在标记处结束前一批并等输出函数返回，再兑现承诺。失败后应停止接收并处理所有未完成的标记。这里的成功只表示输出函数正常返回。若输出端还有缓存，需要把它的刷新动作也纳入确认条件。

## 四、练习代码

- 0 - [交换待写批次，补齐空间等待条件和关闭时的生产者广播。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/05-async-logger/0.cpp)
- 1 - [为每个标记创建独立的 future，按队列顺序确认成功或传回首次写入异常。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/05-async-logger/1.cpp)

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
