# 线程池、异常传递与排空退出

[English](../en/concurrency/08-thread-pool.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 9 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 9 章讨论线程池、工作窃取和中断线程。本章实现一个固定工作线程数、整数返回任务、排空后退出的最小线程池，把退出和异常契约写清楚。

## 三个状态约束

开放时 submit 可以接收任务；close 后拒绝新任务，已经接受的任务继续执行；关闭且队列为空时 worker 才退出。任务执行移到队列锁之外，否则全部工作线程实际上会串行执行，任务内再次提交也可能死锁。

packaged_task 把用户函数的返回值或异常存入 future，避免普通任务异常逃出线程入口。队列保存可复制的 function，因此这里用 shared_ptr 包装只能移动的 packaged_task。该接口只接受 `function<int()>`；它不是任意返回类型、任意 move-only callable 的通用 submit。

## 失败路径也拥有线程

构造第 k 个线程失败时，C++ 不会调用尚未构造完成对象的析构函数。若直接让已有 thread 成员析构，就会 terminate。因此构造函数 catch 路径也必须 close 并 join 已创建的线程，再重新抛出。

析构由拥有者线程调用，先 close 唤醒空闲 worker，再 join；所有同步状态活到等待结束。不能在池内任务中销毁本池，也不能在对象析构开始后继续调用 submit。close 可以与正常 submit 竞争，是否接收由同一锁下的先后顺序决定。调用方不得持有任务所需的锁再等待析构。

## 这个池还缺少哪些工程能力

队列未设容量，提交快于处理时会积压；长期服务应结合上一章的背压协议。排空退出不等于取消：任务若永不返回，析构就永远等待。工作线程阻塞等待同一池的子任务，可能耗尽全部 worker 形成死锁。

C++20 stop_token 提供协作式停止，不能强制终止任意用户代码，也不能把“丢弃未开始任务”和“排空已接受任务”混为同一退出语义。后续实验实现[工作窃取](./21-work-stealing.md)和[通用返回类型](../projects/03-thread-pool.md)，没有实现任务优先级；C++23 并没有一个可以直接替换本类的标准通用 thread_pool 类型。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <utility>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <vector>
#include <stdexcept>

class ThreadPool {
    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<std::function<void()>> tasks_;
    bool closed_ = false;
    std::vector<std::thread> workers_;

    void work() {
        for (;;) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                changed_.wait(lock, [this] { return closed_ || !tasks_.empty(); });
                if (tasks_.empty()) return; // closed and drained
                task = std::move(tasks_.front());
                tasks_.pop_front();
            }
            task(); // execute outside the queue lock
        }
    }
    void join() {
        for (auto& worker : workers_) if (worker.joinable()) worker.join();
    }
public:
    explicit ThreadPool(unsigned count) {
        if (count == 0) throw std::invalid_argument("zero workers");
        workers_.reserve(count);
        try {
            for (unsigned i = 0; i < count; ++i)
                workers_.emplace_back([this] { work(); });
        } catch (...) {
            close();
            join(); // constructor failure still joins already created threads
            throw;
        }
    }
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ~ThreadPool() { close(); join(); }
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        changed_.notify_all();
    }
    std::future<int> submit(std::function<int()> function) {
        auto task = std::make_shared<std::packaged_task<int()>>(std::move(function));
        auto result = task->get_future();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_) throw std::runtime_error("pool closed");
            tasks_.emplace_back([task] { (*task)(); });
        }
        changed_.notify_one();
        return result;
    }
};

bool run_case() {
    bool zero_rejected = false, submission_rejected = false, exception_delivered = false;
    try { ThreadPool invalid(0); }
    catch (const std::invalid_argument&) { zero_rejected = true; }
    std::future<int> drained;
    {
        ThreadPool pool(2);
        auto value = pool.submit([] { return 42; });
        auto error = pool.submit([]() -> int { throw std::runtime_error("task failure"); });
        drained = pool.submit([] { return 7; });
        pool.close();
        try { (void)pool.submit([] { return 0; }); }
        catch (const std::runtime_error&) { submission_rejected = true; }
        if (value.get() != 42) return false;
        try { (void)error.get(); }
        catch (const std::runtime_error&) { exception_delivered = true; }
    }
    return zero_rejected && submission_rejected && exception_delivered && drained.get() == 7;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/08-thread-pool/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 08-thread-pool
d2x checker concurrency-08-thread-pool-0
mcpp test -p solutions concurrency/08-thread-pool
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
