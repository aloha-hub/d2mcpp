<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/16-memory-orders.html
[English]: ./16-memory-orders.html

# Six memory orders and a two-way handoff

C++11 introduced `std::memory_order`. In the example for Chapter 5, a reader acknowledges a message. We separate address dependencies, publication of ordinary data and counting.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/memory_order) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/16-memory-orders.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/16-memory-orders/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

One atomic slot first carries an address to the reader, then a null pointer back to the writer. Both directions communicate ordinary data. To decide which reads are safe, identify the write observed by each load.

## I. Basic usage and scenarios

| Order | Role in this protocol |
| --- | --- |
| `relaxed` | Count copies. Each atomic object has its own modification order. This adds no synchronization for other objects. |
| `consume` | In C++11–23 the loaded address carries a data dependency to `*p`. |
| `acquire` | After observing the acknowledgement, the writer can read `receipt`. |
| `release` | Publish the pointer after writing `payload` and `factor`. |
| `acq_rel` | One read-modify-write acquires the message and releases the receipt. |
| `seq_cst` | The default. Sequentially consistent operations participate in a single total order, with acquire semantics for reads and release semantics for writes. |

The reader deliberately reads `factor` **after** the exchange. Its address is independent of `p`. Prefer an acquire load of the pointer in new code.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>
#include <thread>

bool run_case() {
    constexpr auto count_order = std::memory_order_relaxed;
    constexpr auto exchange_order = std::memory_order_acq_rel;
    constexpr auto publish_order = std::memory_order_release;
    constexpr auto receive_order = std::memory_order_acquire;
    static_assert(count_order == std::memory_order_relaxed, "count only");
    static_assert(exchange_order == std::memory_order_acq_rel, "read and publish");
    static_assert(publish_order == std::memory_order_release, "publish payload");
    static_assert(receive_order == std::memory_order_acquire, "read receipt");

    int payload = 0, factor = 0, receipt = 0;
    std::atomic<int*> slot{nullptr};
    std::atomic<int> copies{0};
    auto reader = std::async(std::launch::async, [&] {
        int* p;
        while (!(p = slot.load(std::memory_order_consume)))
            std::this_thread::yield();
        receipt = *p;
        copies.fetch_add(1, count_order);
        int* old = slot.exchange(nullptr, exchange_order);
        return old == p && receipt * factor == 42;
    });
    payload = 7;
    factor = 6;
    slot.store(&payload, publish_order);
    while (slot.load(receive_order) != nullptr)
        std::this_thread::yield();
    const int echoed = receipt;
    return reader.get() && echoed == 7
        && copies.load(std::memory_order_seq_cst) == 1;
}

int main() { return !run_case(); }
```

**Trace the result**

The writer stores `&payload`. Write-read coherence prevents a later load on that thread from going back to the initial null. Only the reader clears the slot. Its exchange reads the published pointer, so the reader can use the factor 6. Observing the new null lets the writer read the receipt 7 before `get()`. The final count could also use a relaxed load thanks to `get()`.

## II. Real-world case - MSVC STL `<atomic>`

[atomic · L296-L310](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L296-L310) (abridged, with internal macros and names from the repository snapshot).

```cpp
inline void _Check_load_memory_order(const memory_order _Order) noexcept {
    switch (_Order) {
    case memory_order_relaxed:
    case memory_order_consume:
    case memory_order_acquire:
    case memory_order_seq_cst:
        // nothing to do
        break;
    case memory_order_release:
    case memory_order_acq_rel:
    default:
        _INVALID_MEMORY_ORDER;
        break;
    }
}
```

This check lists the valid orders for a plain load. It has no write side to release anything. A plain store allows only relaxed, release and seq_cst. A failed compare-exchange is also a read.

## III. Caveats

Checking `p != nullptr` does not give unrelated reads an address dependency. Passing a test cannot justify a weaker order. `yield` is a scheduling hint with no time bound. Even sequential consistency cannot turn a sequence of operations into a transaction.

## IV. Practice

- 0 - [Choose the weakest sufficient orders for the counter, the two-way exchange, publication and reading the acknowledgement.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/16-memory-orders/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/16-memory-orders/0.cpp`

```bash
d2x checker concurrency-16-memory-orders-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Revisit [one-way publication](./04-memory-model.md) and [conditional updates](./13-cas-budget.md). Implementations commonly strengthen consume to acquire. C++26 deprecates consume and gives it acquire semantics. See [WG21 P3475R2](https://wg21.link/p3475r2).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
