<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/17-lock-free-stack.html
[English]: ./17-lock-free-stack.html

# A Treiber stack with batch reclamation

Implement the stack operations from Chapter 7 with C++11 atomic pointers. First decide how long nodes live, then reason about competition for the top.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/17-lock-free-stack.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/17-lock-free-stack/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Two threads see A at the top and record B as its successor. Only one may remove A. The other thread could still be about to read `A->next`, so the winner cannot immediately free or rewrite A.

## I. Basic usage and scenarios

1. Reserve storage for the batch at construction. A monotonic `used_` gives each successful claimant an exclusive index.
2. A node is mutable until publication and immutable afterwards. A failed push CAS writes the current top back into the new node’s `next`, ready for another attempt.
3. A successful CAS on `top_` is the linearization point of that update. A pop that observes null can report an empty stack. Recheck the updated pointer after failure.
4. Destroy the stack only after all users finish. Old pointers stay valid through the last operation.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <future>
#include <vector>

template<std::size_t Capacity>
class BatchStack {
    struct Node { int value; Node* next; };
    std::array<Node, Capacity> nodes_{};
    std::atomic<std::size_t> used_{0};
    std::atomic<Node*> top_{nullptr};
public:
    bool try_push(int value) {
        auto i = used_.load();
        do {
            if (i == Capacity) return false;
        } while (!used_.compare_exchange_strong(i, i + 1));
        Node* fresh = &nodes_[i];
        fresh->value = value;
        fresh->next = top_.load();
        while (!top_.compare_exchange_strong(fresh->next, fresh)) {}
        return true;
    }

    bool try_pop(int& value) {
        Node* seen = top_.load();
        while (seen) {
            if (top_.compare_exchange_strong(seen, seen->next)) {
                value = seen->value;
                return true;
            }
        }
        return false;
    }

    bool uses_lock_free_atomics() const {
        return used_.is_lock_free() && top_.is_lock_free();
    }
};

bool run_case() {
    BatchStack<2> small;
    int item = -1;
    if (small.try_pop(item) || !small.try_push(5) || !small.try_push(7)
        || !small.try_pop(item) || item != 7 || !small.try_pop(item)
        || item != 5 || small.try_push(9)) return false;

    BatchStack<128> stack;
    auto fill = [&](int start) {
        for (int i = 0; i < 64; ++i)
            if (!stack.try_push(start + i)) return false;
        return true;
    };
    auto producer = std::async(std::launch::async, fill, 64);
    if (!fill(0) || !producer.get()) return false;
    auto drain = [&] {
        std::vector<int> items;
        int v;
        while (stack.try_pop(v)) items.push_back(v);
        return items;
    };
    auto consumer = std::async(std::launch::async, drain);
    auto items = drain();
    auto rest = consumer.get();
    items.insert(items.end(), rest.begin(), rest.end());
    std::sort(items.begin(), items.end());
    if (items.size() != 128) return false;
    for (int i = 0; i < 128; ++i) if (items[i] != i) return false;
    return !stack.try_pop(item);
}

int main() { return !run_case(); }
```

**Trace the result**

Two pushes yield 7 then 5. The stack is empty but its node budget is exhausted. In the larger batch two producers push concurrently, then two consumers drain concurrently. Sorting and checking every element catches losses and duplicates without assuming which worker wins.

## II. Real-world case - MSVC STL `<atomic>`

[atomic · L1517-L1524](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L1517-L1524) (abridged, with internal macros and names from the repository snapshot).

```cpp
    _TVal fetch_add(const _TVal _Operand, const memory_order _Order = memory_order_seq_cst) noexcept {
        // effectively sequential consistency
        _TVal _Temp{this->load()};
        while (!this->compare_exchange_strong(_Temp, _Temp + _Operand, _Order)) { // keep trying
        }

        return _Temp;
    }
```

The integer addition loop also relies on a failed CAS refreshing the expected value. A stack loop dereferences a pointer too, so we need a lifetime argument for the old object. Ignore the implementation names and macros when reading the retry loop.

## III. Caveats

`Capacity` limits successful reservations over the entire batch. Popping never replenishes the budget. A suspended producer can hold a reserved slot. If both atomic types are lock-free, a failed strong CAS implies progress elsewhere. Individual contenders have no fairness or fixed step bound. This example uses default sequential consistency.

## IV. Practice

- 0 - [Refresh the new node’s successor on failed push and advance the top to its old successor on successful pop.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/17-lock-free-stack/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/17-lock-free-stack/0.cpp`

```bash
d2x checker concurrency-17-lock-free-stack-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

This uses C++11 CAS. Compare [queue sentinels](./18-lock-free-queue.md), [node reuse and ABA](./19-aba-reclamation.md) and [reclamation during execution](./20-hazard-pointers.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
