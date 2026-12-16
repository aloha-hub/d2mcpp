# 有界队列、背压与关闭协议

[English](../en/concurrency/05-lock-based-queue.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 6 章 · 示例最低标准 C++17，课程练习统一使用 C++23。

原书第 6 章强调：并发容器首先要定义操作语义、异常路径和不变量。本章把队列具体化为容量固定、允许多个生产者/消费者调用的整数队列。

## 契约先于实现

| 操作 | 开放状态 | 关闭状态 |
| --- | --- | --- |
| push | 满时等待空位 | 返回 false，不再接收 |
| pop | 空时等待元素 | 先排空已有元素，再返回 nullopt |
| close | 设置关闭状态并唤醒所有等待者 | 重复调用无副作用 |

容量必须大于零。容量限制给生产者施加背压，避免任务无限积压。`items_.size() <= capacity_`、关闭后不再入队、每个元素至多出队一次，是同一互斥量下的不变量。

## 把检查与取出放进同一个操作

不要先调用 empty 再调用 pop：两次加锁之间可能有其他消费者先取走最后一个元素。示例的 pop 将等待、读取、移除作为同一个受保护操作，返回值持有独立数据，不泄漏容器内部引用。

关闭要唤醒两组等待者：空队列上的消费者和满队列上的生产者。只通知 readable 会让生产者永远等不到退出机会。析构本身不负责取消其他线程；拥有者应先 close，再 join 所有使用者，最后销毁队列。

为缩小异常分析范围，元素固定为 int。入队分配失败时解锁并唤醒另一个生产者，避免有空位却无人继续尝试。推广到泛型类型时，要分析分配失败、移动/复制抛异常，以及失败后是否需额外唤醒其他等待者，不能直接把 int 替换成 T 就宣称具有同样的异常保证。单锁版本也不承诺公平性。

## 可运行示例

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <condition_variable>
#include <mutex>
#include <deque>
#include <optional>
#include <stdexcept>
#include <thread>

class BoundedQueue {
    std::mutex mutex_;
    std::condition_variable readable_, writable_;
    std::deque<int> items_;
    const std::size_t capacity_;
    bool closed_ = false;
public:
    explicit BoundedQueue(std::size_t capacity) : capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("zero capacity");
    }
    bool push(int value) {
        std::unique_lock<std::mutex> lock(mutex_);
        writable_.wait(lock, [this] { return closed_ || items_.size() < capacity_; });
        if (closed_) return false;
        try {
            items_.push_back(value);
        } catch (...) {
            lock.unlock();
            writable_.notify_one(); // let another producer use the available slot
            throw;
        }
        lock.unlock();
        readable_.notify_one();
        return true;
    }
    std::optional<int> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        readable_.wait(lock, [this] { return closed_ || !items_.empty(); });
        if (items_.empty()) return std::nullopt;
        const int value = items_.front();
        items_.pop_front();
        lock.unlock();
        writable_.notify_one();
        return value;
    }
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        readable_.notify_all();
        writable_.notify_all();
    }
};

bool run_case() {
    bool rejected_zero = false;
    try { BoundedQueue invalid(0); }
    catch (const std::invalid_argument&) { rejected_zero = true; }
    BoundedQueue queue(1);
    int sum = 0, count = 0;
    std::thread consumer([&] {
        while (auto value = queue.pop()) { sum += *value; ++count; }
    });
    try {
        for (int i = 1; i <= 100; ++i) queue.push(i);
    } catch (...) {
        queue.close();
        consumer.join();
        throw;
    }
    queue.close();
    queue.close(); // idempotent
    consumer.join();
    BoundedQueue drain(2);
    drain.push(7);
    drain.push(9);
    drain.close();
    return rejected_zero && sum == 5050 && count == 100 && !queue.push(101) &&
           !queue.pop() && drain.pop() == 7 && drain.pop() == 9 && !drain.pop();
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/05-lock-based-queue/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 05-lock-based-queue
d2x checker concurrency-05-lock-based-queue-0
mcpp test -p solutions concurrency/05-lock-based-queue
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
