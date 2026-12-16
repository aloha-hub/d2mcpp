# A thread pool with futures and draining shutdown

[中文](../../concurrency/08-thread-pool.html)

> [Concurrency module](./00-overview.md) · Book chapter 9 · Example minimum C++11; course exercises use C++23.

Book chapter 9: the pool accepts integer-returning copyable callables while open, rejects submissions after close, and drains accepted tasks before exiting. Execute tasks outside the queue lock. Packaged_task transports user exceptions through futures; shared ownership makes its wrapper storable in std::function.

If construction fails after some workers start, the incomplete object's destructor is not called. The catch path must close and join those workers before rethrowing. The owner's destructor also closes and joins while synchronization state remains alive.

Destroy the pool from an owning thread, never one of its own tasks. Do not call methods after destruction begins or hold locks workers need while joining. A worker waiting for a child task in the same saturated pool can deadlock. The queue is unbounded, tasks must eventually return, and draining is not cancellation. Backpressure, work stealing, priorities, move-only callables, and generic results need explicit extensions. C++20 stop_token is cooperative; C++23 has no standard general-purpose thread_pool replacement.

See [work stealing](./21-work-stealing.md) and the [generic thread pool](../projects/03-thread-pool.md) for the next two extensions.

## Runnable example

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

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/08-thread-pool/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 08-thread-pool
d2x checker concurrency-08-thread-pool-0
mcpp test -p solutions concurrency/08-thread-pool
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
