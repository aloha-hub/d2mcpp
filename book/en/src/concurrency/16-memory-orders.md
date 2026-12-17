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

## Advanced lab · Can both producers see the complete sum?

Each producer writes one ordinary integer once. Whoever notices that both are ready may read their sum. Use small positive inputs with a representable sum and reserve zero for an incomplete pair. Can one atomic mask do this without either producer waiting?

| Mask modification order | Ordinary write | Mask written by `fetch_or` | Subsequent `poll` |
| --- | --- | --- | --- |
| A first | `values_[0] = 15` | 01 | May see 01 or 11 |
| B second | `values_[1] = 27` | 11 | Must see 11 |

1. A read-modify-write reads the immediately preceding value in modification order, so the second update retains the first bit.
2. The second update belongs to the **release sequence** headed by the first release and is itself a release. An acquire reading 11 synchronizes with both publications. Both ordinary writes happen before the sum.
3. The second producer loads after its own update. Write-read coherence rules out going back to 01. At least one producer must return the sum.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>

constexpr auto mark = std::memory_order_release;
constexpr auto inspect = std::memory_order_acquire;
constexpr unsigned both = 1u | 2u;
static_assert(mark == std::memory_order_release, "publish without acquiring");
static_assert(inspect == std::memory_order_acquire, "receive both writes");
static_assert(both == 3u, "require both producers");

class PairSum {
    int values_[2] = {};
    std::atomic<unsigned> ready_{0};
public:
    int poll() const {
        if (ready_.load(inspect) != both) return 0;
        return values_[0] + values_[1];
    }

    template<unsigned I>
    int publish(int value) {
        static_assert(I < 2, "one slot per producer");
        values_[I] = value;
        ready_.fetch_or(1u << I, mark);
        return poll();
    }
};

bool run_case() {
    PairSum left, right;
    if (left.poll() != 0 || left.publish<0>(12) != 0 ||
        left.publish<1>(30) != 42 || right.publish<1>(6) != 0 ||
        right.publish<0>(4) != 10) return false;

    PairSum joint;
    auto producer = std::async(std::launch::async, [&] {
        return joint.publish<0>(15);
    });
    const int b = joint.publish<1>(27);
    const int a = producer.get();
    return (a == 0 || a == 42) && (b == 0 || b == 42) &&
           (a == 42 || b == 42) && joint.poll() == 42;
}

int main() { return !run_case(); }
```

**Test the argument.** With a load followed by a store, both threads might start from 00 and lose a bit. Even forcing the second store to write 11 would leave a gap. A plain atomic store by another thread does not continue the first producer's release sequence. Seeing the same bit pattern alone cannot justify ordinary reads.

B polls before `get()` and the test also forces both serial orders. Static assertions reject answers that could leave ordinary accesses unsynchronized. This design is one-shot. Both readers might return 42, so charging an account once would require a separate election. Before resetting the mask, also ensure all old readers have finished.

## IV. Practice

- 0 - [Choose the weakest sufficient orders for the counter, the two-way exchange, publication and reading the acknowledgement.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/16-memory-orders/0.cpp)
- 1 - [Choose the weakest orders for publishing and reading the mask and require both completion bits.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/16-memory-orders/1.cpp)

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
