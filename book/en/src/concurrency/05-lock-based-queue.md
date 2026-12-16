# A bounded queue with backpressure and close

[中文](../../concurrency/05-lock-based-queue.html)

> [Concurrency module](./00-overview.md) · Book chapter 6 · Example minimum C++17; course exercises use C++23.

Book chapter 6: define the contract before choosing locks. Open pushes wait for capacity; closed pushes return false. Pop drains accepted items after close and returns nullopt when closed and empty. Close is idempotent and wakes both producers and consumers.

A single mutex protects capacity, contents, and close state. Combining check-and-pop prevents the logical race in separate empty/pop calls. Return independent values rather than references escaping the lock. The owner closes the queue, joins every user, then destroys it.

This integer queue supports multiple producers and consumers, with backpressure but no fairness promise. If insertion allocation fails, wake another producer so available capacity is not stranded. Generalizing to arbitrary T requires a new analysis of throwing moves, allocation failures, and notifications on failure; replacing int mechanically does not preserve all guarantees.

## Runnable example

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

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/05-lock-based-queue/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 05-lock-based-queue
d2x checker concurrency-05-lock-based-queue-0
mcpp test -p solutions concurrency/05-lock-based-queue
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
