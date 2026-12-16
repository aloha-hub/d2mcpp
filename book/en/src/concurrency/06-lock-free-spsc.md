# Nonblocking foundations: an SPSC ring

[中文](../../concurrency/06-lock-free-spsc.html)

> [Concurrency module](./00-overview.md) · Book chapter 7 · Example minimum C++11; course exercises use C++23.

Book chapter 7 covers lock-free structures and reclamation. This entry example fixes storage and element type, and allows exactly one producer and one consumer. One slot is reserved, so usable capacity is Slots minus one. Failure means full or empty, not an unconditional promise of success.

The producer releases the write index after filling a slot; the consumer acquires it before reading. The consumer also releases the read index after reading; the producer acquires it before reuse. Both edges are necessary to protect ordinary int slots.

Each try operation has bounded steps, but implementation progress also depends on whether atomic<size_t> is lock-free; query is_lock_free. Caller retry loops have no completion bound. A spinlock is not a lock-free algorithm. Dynamic linked structures additionally require ABA analysis and safe reclamation such as hazard pointers or epochs; successful CAS alone does not authorize deleting a node another thread might still reference.

## Runnable example

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <atomic>
#include <array>
#include <thread>

template<std::size_t Slots>
class SpscRing {
    static_assert(Slots >= 2, "one slot is reserved");
    std::array<int, Slots> data_{};
    std::atomic<std::size_t> read_{0}, write_{0};
public:
    bool try_push(int value) { // exactly one producer
        const auto write = write_.load(std::memory_order_relaxed);
        const auto next = (write + 1) % Slots;
        if (next == read_.load(std::memory_order_acquire)) return false;
        data_[write] = value;
        write_.store(next, std::memory_order_release);
        return true;
    }
    bool try_pop(int& value) { // exactly one consumer
        const auto read = read_.load(std::memory_order_relaxed);
        if (read == write_.load(std::memory_order_acquire)) return false;
        value = data_[read];
        read_.store((read + 1) % Slots, std::memory_order_release);
        return true;
    }
    bool indices_are_lock_free() const {
        return read_.is_lock_free() && write_.is_lock_free();
    }
};

bool run_case() {
    SpscRing<3> boundary; // usable capacity is two
    int value = 0;
    if (boundary.try_pop(value) || !boundary.try_push(7) ||
        !boundary.try_push(9) || boundary.try_push(11)) return false;
    if (!boundary.try_pop(value) || value != 7 || !boundary.try_push(11)) return false;
    if (!boundary.try_pop(value) || value != 9 ||
        !boundary.try_pop(value) || value != 11 || boundary.try_pop(value)) return false;
    SpscRing<8> queue;
    bool ordered = true;
    std::thread consumer([&] {
        for (int i = 0; i < 5000; ++i) {
            int item = 0;
            while (!queue.try_pop(item)) std::this_thread::yield();
            if (item != i) ordered = false;
        }
    });
    for (int i = 0; i < 5000; ++i)
        while (!queue.try_push(i)) std::this_thread::yield();
    consumer.join();
    return ordered;
}

int main() { return !run_case(); }
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/06-lock-free-spsc/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 06-lock-free-spsc
d2x checker concurrency-06-lock-free-spsc-0
mcpp test -p solutions concurrency/06-lock-free-spsc
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
