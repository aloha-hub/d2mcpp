# Condition variables, futures, and deadlines

[中文](../../concurrency/03-synchronization.html)

> [Concurrency module](./00-overview.md) · Book chapter 4 · Example minimum C++11; course exercises use C++23.

Book chapter 4: a condition variable has no stored notification count. Keep the condition under the same mutex and use a predicate wait to handle early notifications, spurious wakeups, and competing consumers. Waiting releases the lock atomically and reacquires it before returning.

Use one steady_clock deadline for a total time budget. Repeating a full relative wait after every wake can extend the budget. Tests below use an expired deadline rather than requiring prompt scheduling.

Future wait observes readiness; get retrieves the value or rethrows the task exception. A plain future is normally invalid after get. Shared future permits repeated retrieval, not arbitrary concurrent mutation of its value. Default async permits deferred execution; explicit launch::async requires asynchronous execution. The final release of an async shared state can wait, including some shared_future releases. Standard C++23 future has no then member.

## Runnable example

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

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/03-synchronization/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 03-synchronization
d2x checker concurrency-03-synchronization-0
mcpp test -p solutions concurrency/03-synchronization
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
