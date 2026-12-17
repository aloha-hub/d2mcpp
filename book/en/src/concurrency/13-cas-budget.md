<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/13-cas-budget.html
[English]: ./13-cas-budget.html

# Conditional reservations with compare_exchange

Two requests need three slots each from a budget of five. C++11 compare exchange makes the update conditional. See Chapters 5 and 7.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/13-cas-budget.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/13-cas-budget/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Separate atomic load and subtraction allow both checks to observe five and leave minus one.

## I. Basic usage and scenarios

On failure the expected argument receives an observed value. Recheck capacity and recompute the desired value. A weak operation may fail spuriously.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>

bool reserve(std::atomic<int>& left, int n) {
    if (n <= 0) return false;
    int seen = left.load(std::memory_order_relaxed);
    while (seen >= n) {
        if (left.compare_exchange_weak(seen, seen - n,
                std::memory_order_relaxed, std::memory_order_relaxed))
            return true;
    }
    return false;
}

bool run_case() {
    std::atomic<int> left{5};
    auto a = std::async(std::launch::async, [&] { return reserve(left, 3); });
    bool b = reserve(left, 3);
    return a.get() != b && left.load() == 2 && !reserve(left, 0)
        && reserve(left, 2) && !reserve(left, 1) && left.load() == 0;
}

int main() { return !run_case(); }
```

**Trace the result**

After one write of two a stale expectation of five fails. Test zero requests, exact exhaustion and refusal too.

## II. Real-world case - MSVC STL `<atomic>`

[atomic · L2237-L2240](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L2237-L2240) (abridged, with internal macros and names from the repository snapshot).

```cpp
    bool compare_exchange_weak(
        _Ty& _Expected, const _Ty _Desired, const memory_order _Success, const memory_order _Failure) noexcept {
        return this->compare_exchange_strong(_Expected, _Desired, _Combine_cas_memory_orders(_Success, _Failure));
    }
```

This implementation delegates weak to strong. Portable code still handles spurious failures. Notice the writable reference.

## III. Caveats

Relaxed ordering covers a single counter without unrelated publication. Failure cannot use release or acq_rel. This design addresses neither pointer reclamation nor ABA and does not assume lock freedom.

## Advanced lab · Reserve worker slots and memory pages in one CAS

A job requires both worker slots and memory pages. Charging separately and rolling the first charge back can cause a competing job to be rejected during the gap. Give each balance eight bits in an unsigned word, with pages in the low field. Both start in the range 0 through 255. One comparison can now decide the entire request.

| Request | Observed (slots, pages) | Demand | Outcome and balance |
| --- | --- | --- | --- |
| A | (5, 9) | (2, 4) | Granted, (3, 5) |
| B | (5, 9) | (2, 3) | Retry, (3, 5) |
| B recomputes | (3, 5) | (2, 3) | Granted, (1, 2) |
| C | (5, 9) | (1, 3) | Retry, (1, 2) |
| C recomputes | (1, 2) | (1, 3) | Denied, (1, 2) |

Expose one `attempt` at a time and give three clients identical initial snapshots on one thread. This forces both outcomes after contention. Strong CAS rules out spurious failure. Success leaves `seen` holding the old expectation, so load a fresh snapshot for a new request.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>

unsigned quotas(unsigned slots, unsigned pages) {
    return (slots << 8) | pages;
}

enum class Result { granted, denied, retry };

Result attempt(std::atomic<unsigned>& balance, unsigned& seen,
               unsigned slots, unsigned pages) {
    const unsigned free_slots = seen >> 8;
    const unsigned free_pages = seen & 255u;
    if (!slots || !pages || slots > free_slots || pages > free_pages)
        return Result::denied;
    const unsigned target = quotas(free_slots - slots, free_pages - pages);
    if (balance.compare_exchange_strong(seen, target, std::memory_order_relaxed))
        return Result::granted;
    return Result::retry;
}

bool run_case() {
    using R = Result;
    std::atomic<unsigned> balance{quotas(5, 9)};
    unsigned a = balance.load(), b = a, c = a;
    if (attempt(balance, a, 2, 4) != R::granted ||
        attempt(balance, b, 2, 3) != R::retry || b != quotas(3, 5) ||
        attempt(balance, b, 2, 3) != R::granted || balance.load() != quotas(1, 2))
        return false;
    if (attempt(balance, c, 1, 3) != R::retry || c != quotas(1, 2) ||
        attempt(balance, c, 1, 3) != R::denied ||
        attempt(balance, c, 2, 1) != R::denied ||
        attempt(balance, c, 1, 0) != R::denied ||
        attempt(balance, c, 0, 1) != R::denied || balance.load() != quotas(1, 2))
        return false;
    return attempt(balance, c, 1, 2) == R::granted && balance.load() == 0;
}

int main() { return !run_case(); }
```

**Diagnose a borrow.** Try balance (2, 1) and demand (1, 2). The packed balance compares larger, yet subtraction produces (0, 255). Check the fields separately first. If B leaves (3, 6) after retrying, it reused its first target and overwrote A's charge.

Here balances only decrease. Each snapshot comes from a load or failed CAS within the request. A denial can be traced to that observation. A grant takes effect at the successful CAS. Reusing pages would also require rules for snapshot validity and publication of page contents. `relaxed` only protects the accounting word.

## IV. Practice

- 0 - [Recheck capacity and recompute the target on every retry.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/13-cas-budget/0.cpp)
- 1 - [Decode and check both balances, then distinguish a stale snapshot from insufficient quota.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/13-cas-budget/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/13-cas-budget/0.cpp`

```bash
d2x checker concurrency-13-cas-budget-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare [publication](./04-memory-model.md) and [logical races](./10-testing-debugging.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
