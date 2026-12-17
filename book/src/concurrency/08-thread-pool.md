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

## 进阶实验 · 取消排队任务后，谁来兑现 future

把线程池中的任务队列单独拿出来测试。服务退出时可以取消排队的请求，但工作线程一旦领走任务，就负责给调用者交付结果。这里按**领取**划界，领取和实际开始调用之间可能隔了很久。

| 时刻 | 队列 | 工作者持有 | 调用者观察 |
| --- | --- | --- | --- |
| 提交 A、B、C | A B C | 空 | 三个 future 都未就绪 |
| 领取 A | B C | A | A 仍未就绪 |
| 取消并返回 | 空，已关闭 | A | B、C 就绪，存有异常 |
| 工作者调用 A | 空，已关闭 | 空 | A 得到 42 |

把未执行的 `packaged_task` 销毁时，它会放弃共享状态，仍在等待结果的 future 可取出 `broken_promise`。试着先写下报错发生在哪一端，再读 `broken`。这里每个提交的任务都是未调用过的新任务，拒绝时调用方保留原对象。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <chrono>
#include <cstddef>
#include <future>
#include <list>
#include <mutex>
#include <utility>

using Job = std::packaged_task<int()>;

class Pending {
    std::mutex mutex_;
    std::list<Job> jobs_;
    bool closed_ = false;
public:
    bool submit(Job& job) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_ || !job.valid()) return false;
        jobs_.push_back(std::move(job));
        return true;
    }

    Job claim() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (jobs_.empty()) return Job{};
        Job job = std::move(jobs_.front());
        jobs_.pop_front();
        return job;
    }

    std::size_t cancel_pending() {
        std::list<Job> dropped;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
            dropped.swap(jobs_);
        }
        return dropped.size();
    }
};

bool broken(std::future<int>& result) {
    if (result.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return false;
    try { (void)result.get(); }
    catch (const std::future_error& e) {
        return e.code() == std::make_error_code(std::future_errc::broken_promise);
    }
    return false;
}

bool run_case() {
    Pending q;
    Job first([] { return 42; }), second([] { return 7; }), third([] { return 8; });
    auto a = first.get_future(), b = second.get_future(), c = third.get_future();
    if (!q.submit(first) || !q.submit(second) || !q.submit(third) || q.submit(first))
        return false;
    Job owned = q.claim();
    if (!owned.valid() || q.cancel_pending() != 2 || q.cancel_pending() != 0 ||
        q.claim().valid() || !broken(b) || !broken(c)) return false;

    Job late([] { return 9; });
    if (q.submit(late) || !late.valid()) return false;
    auto worker = std::async(std::launch::async, std::move(owned));
    worker.get();
    return a.wait_for(std::chrono::seconds(0)) == std::future_status::ready &&
           a.get() == 42;
}

int main() { return !run_case(); }
```

**排查 future 一直未就绪。** 先看是否还留有任务对象，例如原池中持有 `shared_ptr` 的另一个闭包。此处在锁内关闭入口、交换整个链表，退出临界区后才销毁任务，避免在锁内运行被捕获对象的析构函数。`wait_for(0)` 只探测已经确定的后置条件，漏掉销毁也不会让检查无限等待。

`worker.get()` 等待调用完成，`a.get()` 读取用户结果。接回真实线程池还要唤醒空闲工作线程并等待已领取的任务结束。若调用者需要区分主动取消与意外丢失生产者，应设计专门的取消结果，两种情况都可能产生 `broken_promise`。

## 动手练习

- 0 - [用 future 传递任务结果与异常，关闭时排空线程池。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/08-thread-pool/0.cpp)
- 1 - [关停提交并在锁外丢弃待领任务，检查取消的错误码。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/08-thread-pool/1.cpp)

依次补全两个练习中的 `D2X_YOUR_ANSWER`，每题通过检查后删除该题的 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 08-thread-pool
d2x checker concurrency-08-thread-pool-0
mcpp test -p solutions concurrency/08-thread-pool
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
