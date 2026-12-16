# Roadmap and a first concurrent program

[中文](../../concurrency/00-overview.html)

> [Concurrency module](./00-overview.md) · Book chapter 1 · Example minimum C++11; course exercises use C++23.

Concurrency organizes overlapping tasks; parallelism uses execution resources at the same time. Establish a sequential baseline before adding workers.

This module follows the eleven chapters of Anthony Williams, *C++ Concurrency in Action, Second Edition*, using the supplied Wang Gaofei translation as a reading reference. Explanations and exercises are newly written for this project. Experimental TS facilities such as future continuations and executors are not portable C++17/20/23 interfaces.

Read 00–05 for the foundations, then 04 before 06. Chapters 07–10 cover decomposition, a draining thread pool, parallel algorithm contracts, and testing. For 00-10 add one to get the second edition chapter. In the 527-page Chen translation, Chapter 10 covers testing. See the [reading map](../base/reading-map.md). Lessons 11-15 extend the course with retryable initialization, shared results, CAS, message passing and cooperative stop. Prerequisites: references, lambdas, RAII, move semantics, exceptions, and containers.

The worker writes `result`; the main thread reads only after a successful join. Thread completion synchronizes with that return, so this ordinary integer is safe. `hardware_concurrency()` is only a hint and may be zero; resource limits and task size also matter.

## Advanced work

From [memory orders](./16-memory-orders.md) to [hazard pointers](./20-hazard-pointers.md), compare batch reclamation and live scans. Continue from [work stealing](./21-work-stealing.md) to [ThreadSanitizer](./24-thread-sanitizer.md). Follow 08 with the [generic pool](../projects/03-thread-pool.md), or 14 with [channels](../projects/06-messaging.md) and the [ATM](../projects/07-atm.md).

## Runnable example

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <thread>
#include <algorithm>

bool run_case() {
    int result = 0;
    std::thread worker([&result] { result = 42; });
    worker.join();
    const unsigned hint = std::thread::hardware_concurrency();
    const unsigned budget = std::max(1u, hint);
    return result == 42 && budget >= 1;
}

int main() { return !run_case(); }
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/00-overview/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 00-overview
d2x checker concurrency-00-overview-0
mcpp test -p solutions concurrency/00-overview
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
