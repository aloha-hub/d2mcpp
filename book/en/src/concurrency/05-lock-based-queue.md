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

## Advanced lab · Retry an entire batch without losing ownership

A log record arrives as a header and a body. Separate calls to `push` let another producer interleave a record or shutdown strand half of one. Here `offer` decides as soon as it acquires the lock. Success transfers the entire batch. On failure the caller keeps every node. An empty `try_pop` only describes the instant of inspection.

| Step | One history in which A gets the lock first | Queue (capacity 3) |
| --- | --- | --- |
| 1 | One item already present, A offers 1 and 2 | 0, 1, 2 |
| 2 | B offers 3 and 4 with no space left | 0, 1, 2 |
| 3 | Consumer takes 0, B retries one slot short | 1, 2 |
| 4 | Consumer takes 1, B appends both nodes | 2, 3, 4 |

Classify failures first. Closure takes precedence. While open, an empty batch or one larger than total capacity can never succeed. Only temporary pressure warrants a retry. Subtracting occupancy from capacity before comparing avoids unsigned overflow in a size sum.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <future>
#include <list>
#include <mutex>
#include <optional>

enum class Admission { accepted, invalid, full, closed };

class BatchQueue {
    std::mutex mutex_;
    std::list<int> items_;
    const std::size_t limit_ = 3;
    bool closed_ = false;
public:
    Admission offer(std::list<int>& batch) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) return Admission::closed;
        if (batch.empty() || batch.size() > limit_) return Admission::invalid;
        if (batch.size() > limit_ - items_.size()) return Admission::full;
        items_.splice(items_.end(), batch);
        return Admission::accepted;
    }

    std::optional<int> try_pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (items_.empty()) return std::nullopt;
        int value = items_.front();
        items_.pop_front();
        return value;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
    }
};

bool run_case() {
    using A = Admission;
    BatchQueue q;
    std::list<int> empty, big{1, 2, 3, 4}, first{0}, a{1, 2}, b{3, 4};
    if (q.offer(empty) != A::invalid || q.offer(big) != A::invalid ||
        big != std::list<int>{1, 2, 3, 4} || q.offer(first) != A::accepted ||
        !first.empty()) return false;

    auto other = std::async(std::launch::async, [&] { return q.offer(a); });
    auto right = q.offer(b);
    auto left = other.get();
    const bool a_won = left == A::accepted;
    if ((a_won ? right : left) != A::full || (!a_won && right != A::accepted))
        return false;
    auto& retry = a_won ? b : a;
    int win = a_won ? 1 : 3, lose = a_won ? 3 : 1;
    if (!(a_won ? a : b).empty() || retry != std::list<int>{lose, lose + 1})
        return false;

    if (q.try_pop() != 0 || q.offer(retry) != A::full ||
        q.try_pop() != win || q.offer(retry) != A::accepted ||
        !retry.empty()) return false;
    q.close();
    return q.offer(big) == A::closed && q.try_pop() == win + 1 &&
           q.try_pop() == lose && q.try_pop() == lose + 1 && !q.try_pop();
}

int main() { return !run_case(); }
```

**Trace ownership.** Both requests need the last two slots. The locked `splice` commits the winner. The test waits for `get()` before inspecting A's list and derives the expected order from the winner. If both fail, check the exact-fit comparison. If a retry changes the order, inspect the insertion position and the nodes retained by the loser.

Both lists use default allocators, so a whole-list splice transfers nodes without per-item allocation or moves. Stateful allocators must compare equal. Each producer needs exclusive access to its batch during the call. With blocking admission, waking a single producer whose large batch still cannot fit could leave a smaller eligible batch asleep.

## Exercise

- 0 - [Wake waiters and drain a bounded queue on close.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/05-lock-based-queue/0.cpp)
- 1 - [Distinguish invalid batches from temporary pressure and splice all accepted nodes at the tail.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/05-lock-based-queue/1.cpp)

Fill in `D2X_YOUR_ANSWER` in both exercises in order. Remove each `d2x::wait()` once its checks pass.

```bash
mcpp test -p src/en/concurrency 05-lock-based-queue
d2x checker concurrency-05-lock-based-queue-0
mcpp test -p solutions concurrency/05-lock-based-queue
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
