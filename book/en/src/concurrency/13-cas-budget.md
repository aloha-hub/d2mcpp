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

## IV. Practice

- 0 - [Recheck capacity and recompute the target on every retry.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/13-cas-budget/0.cpp)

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
