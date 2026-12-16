# Execution policies and parallel reduction

[中文](../../concurrency/09-parallel-algorithms.html)

> [Concurrency module](./00-overview.md) · Book chapter 10 · Example minimum C++17; course exercises use C++23.

Book chapter 10: execution policies specify permissions and callback constraints. C++17 seq and par allow sequenced and potentially parallel execution; par_unseq additionally permits unsequenced calls. C++20 adds unseq. Implementations may still execute serially. Avoid locks and cross-callback waits in unsequenced callbacks.

Uncaught callback exceptions under standard policies terminate the program, including seq. Algorithm allocation failure can instead propagate bad_alloc. Ordinary overloads have different exception contracts.

Reduce may regroup and reorder operations even without a policy; accumulate is an ordered left fold. Floating addition and subtraction need special care. Here integer addition with 0LL is valid only while all permitted intermediate sums remain representable.

Compiler language support does not imply execution-policy library support. Check execution and the parallel_algorithm feature macro, plus backend linkage such as TBB when required. The core exercise uses ordinary reduce. The additional feature-gated probe tests seq only where available and ordinary reduce otherwise; it does not prove parallel execution or backend performance.

## Runnable example

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <numeric>
#include <vector>

long long reduce_values(const std::vector<int>& values) {
    return std::reduce(values.begin(), values.end(), 0LL);
}

bool run_case() {
    const std::vector<int> values{1, -2, 3, 4, 5};
    return reduce_values(values) == 11 && reduce_values({}) == 0 &&
           reduce_values({7}) == 7;
}

int main() { return !run_case(); }
```

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <numeric>
#include <vector>
#if __has_include(<execution>)
#include <execution>
#endif
int main() {
    const std::vector<int> values{1, 2, 3};
#if defined(__cpp_lib_parallel_algorithm) && __cpp_lib_parallel_algorithm >= 201603L
    return std::reduce(std::execution::seq, values.begin(), values.end(), 0) != 6;
#else
    return std::reduce(values.begin(), values.end(), 0) != 6;
#endif
}
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/09-parallel-algorithms/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 09-parallel-algorithms
d2x checker concurrency-09-parallel-algorithms-0
mcpp test -p solutions concurrency/09-parallel-algorithms
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
