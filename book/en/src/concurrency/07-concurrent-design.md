# Partitioning, local reduction, and performance

[中文](../../concurrency/07-concurrent-design.html)

> [Concurrency module](./00-overview.md) · Book chapter 8 · Example minimum C++11; course exercises use C++23.

Book chapter 8: partition read-only input into disjoint half-open ranges, return local sums, and combine them in the caller. Callers must keep input alive and prevent concurrent mutation. Cover remainders, empty input, zero requested workers, and oversized requests. This example caps tasks at eight, uses quotient/remainder partitioning to avoid overflowing n times i, and assumes sums remain representable.

Async propagates results and exceptions; final releases wait for these async tasks on unwinding, keeping borrowed input valid. Tasks do not wait for one another. Async is not a portable reusable thread pool, and small ranges may run faster sequentially.

Measure throughput, tail latency, resource use, and workload size using comparable optimized builds. Shared writes and false sharing often dominate; local reduction reduces them. Alignment and padding should follow measurements rather than a universal cache-line-size assumption.

## Runnable example

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <vector>
#include <future>
#include <numeric>
#include <algorithm>
#include <thread>

long long parallel_sum(const std::vector<int>& values, unsigned requested) {
    if (values.empty()) return 0;
    const std::size_t workers = std::min<std::size_t>(
        values.size(), std::min(8u, std::max(1u, requested)));
    std::vector<std::future<long long>> partials;
    partials.reserve(workers);
    for (std::size_t i = 0; i < workers; ++i) {
        const auto block = values.size() / workers;
        const auto extra = values.size() % workers;
        const auto begin = i * block + std::min(i, extra);
        const auto end = begin + block + (i < extra ? 1 : 0);
        partials.push_back(std::async(std::launch::async, [&, begin, end] {
            return std::accumulate(values.begin() + begin, values.begin() + end, 0LL);
        }));
    }
    long long total = 0;
    for (auto& partial : partials) total += partial.get();
    return total;
}

bool run_case() {
    std::vector<int> values(1003);
    std::iota(values.begin(), values.end(), -501);
    const auto expected = std::accumulate(values.begin(), values.end(), 0LL);
    return parallel_sum(values, 3) == expected && parallel_sum(values, 0) == expected &&
           parallel_sum({}, 4) == 0 && parallel_sum({7}, 100) == 7 &&
           parallel_sum({1, 2, 3, 4, 5}, 2) == 15;
}

int main() { return !run_case(); }
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/07-concurrent-design/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 07-concurrent-design
d2x checker concurrency-07-concurrent-design-0
mcpp test -p solutions concurrency/07-concurrent-design
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
