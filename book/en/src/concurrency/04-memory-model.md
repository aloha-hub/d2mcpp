# The memory model and atomics

[中文](../../concurrency/04-memory-model.html)

> [Concurrency module](./00-overview.md) · Book chapter 5 · Example minimum C++11; course exercises use C++23.

Book chapter 5 establishes sequenced-before, synchronizes-with, and happens-before. Conflicting accesses involving a non-atomic access need an ordering relationship or another applicable standard rule. Otherwise a data race gives undefined behavior.

One producer publishes a payload exactly once. An acquire load reading true from its release store makes the earlier ordinary write visible to the later read. That read intentionally occurs before join. A relaxed statistics counter does not publish unrelated data; volatile provides no thread synchronization.

Seq_cst is often a useful starting point but does not turn multiple operations into one transaction. CAS updates expected on failure; weak CAS may fail spuriously. Failure ordering cannot be release/acq_rel. Release-sequence rules changed in C++20, so older rules involving later same-thread stores must not be carried over blindly. Yield and spinning provide no fairness guarantee.

## Runnable example

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <thread>

bool run_case() {
    int payload = 0;
    std::atomic<bool> ready{false};
    std::atomic<int> statistics{0};
    std::thread producer([&] {
        payload = 42;
        statistics.fetch_add(1, std::memory_order_relaxed);
        ready.store(true, std::memory_order_release);
    });
    while (!ready.load(std::memory_order_acquire)) std::this_thread::yield();
    const int observed = payload; // publication, before join
    producer.join();
    return observed == 42 && statistics.load(std::memory_order_relaxed) == 1;
}

int main() { return !run_case(); }
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/04-memory-model/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 04-memory-model
d2x checker concurrency-04-memory-model-0
mcpp test -p solutions concurrency/04-memory-model
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
