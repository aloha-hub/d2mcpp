# 条件变量、future 与等待期限

[English](../en/concurrency/03-synchronization.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 4 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 4 章用条件变量协调状态变化，用 future 表示一次性结果，并讨论有期限的等待。关键是分清状态、通知和结果所有权。

## 条件变量等待的是受保护的状态

通知没有可供以后消费的计数。先发通知再开始等待时，必须依靠同一互斥量下的 `ready_` 记住事件，否则可能丢失唤醒。谓词版 wait 等价于在循环里检查条件，能处理虚假唤醒和其他线程先消费状态的情况。

wait 会原子地释放锁并进入等待；返回时重新持有锁。示例先更新状态、解锁，再 notify_all，减少被唤醒线程立即争锁的机会。

## 一个固定期限

相对 wait_for 被虚假唤醒后反复重新等待完整时长，可能延长总等待时间。要限制总预算，可先用 steady_clock 计算一个 deadline，再重复使用同一期限。超时不意味着条件永远不会变真；条件也可能恰好在边界被设置。示例使用过去的期限验证状态判断，避免把“必须在若干毫秒内被调度”当成正确性断言。

## future 的三个边界

普通 future 的 get 通常只消费一次，之后不能继续查询等待状态，除非先确认 valid。shared_future 允许多次取结果，但不使结果对象上的任意修改自动线程安全。wait 只等待就绪，get 才取值或重新抛出存储的异常。

async 的默认策略允许 deferred；必须另开线程时显式使用 launch::async。异步任务共享状态的最后一次释放可能等待线程完成，包括特定 shared_future 情况；不能概括为“只有 future 析构会阻塞”。标准 C++23 future 没有 then 成员；跨任务依赖可显式 get，或选择有明确契约的任务库。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <condition_variable>
#include <mutex>
#include <future>
#include <chrono>
#include <stdexcept>

class OneShot {
    std::mutex mutex_;
    std::condition_variable changed_;
    bool ready_ = false;
public:
    void signal() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            ready_ = true;
        }
        changed_.notify_all();
    }
    bool wait_until(std::chrono::steady_clock::time_point deadline) {
        std::unique_lock<std::mutex> lock(mutex_);
        return changed_.wait_until(lock, deadline, [this] { return ready_; });
    }
};

bool run_case() {
    OneShot event;
    const auto past = std::chrono::steady_clock::now() - std::chrono::seconds(1);
    if (event.wait_until(past)) return false;
    event.signal(); // notification before waiting must still work
    if (!event.wait_until(past)) return false;
    auto result = std::async(std::launch::async, []() -> int {
        throw std::runtime_error("task failure");
    });
    result.wait(); // readiness does not retrieve/rethrow the exception
    try { (void)result.get(); }
    catch (const std::runtime_error&) { return !result.valid(); }
    return false;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/03-synchronization/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 03-synchronization
d2x checker concurrency-03-synchronization-0
mcpp test -p solutions concurrency/03-synchronization
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
