<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/18-lock-free-queue.html
[English]: ./18-lock-free-queue.html

# A Michael–Scott queue for multiple producers and consumers

Use C++11 atomic pointers for the multiple-producer, multiple-consumer queue in Chapter 7. Following [Michael and Scott](https://www.cs.rochester.edu/research/synchronization/pseudocode/queues.html), we separate linking a node from advancing the tail and defer reclamation until the end.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/18-lock-free-queue.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/18-lock-free-queue/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

The [single-producer ring](./06-lock-free-spsc.md) has only one writer for its write index. Here two writers can both try to append to the same last node. Other threads should progress even if the winner pauses after linking.

## I. Basic usage and scenarios

`head_` always names a sentinel. The first item follows it. Each `next` changes from null to non-null at most once.

| Observation | Action |
| --- | --- |
| The tail already has a successor | Help move `tail_` forward and retry. |
| The tail has no successor | CAS a new node into the link. Enqueue takes effect here. |
| Head equals tail with a successor | The tail lags. A consumer can advance it too. |
| Head equals tail with no successor | Report empty after validating the head. |
| Head differs from tail | CAS `head_` forward. The winner takes the value stored in the new sentinel. |

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <atomic>
#include <future>
#include <vector>

class BatchQueue {
    struct Node {
        explicit Node(int v) : value(v) {}
        const int value;
        std::atomic<Node*> next{nullptr};
    };
    Node root_{0};
    std::atomic<Node*> head_{&root_}, tail_{&root_};
public:
    ~BatchQueue() {
        Node* p = root_.next.load();
        while (p) {
            Node* next = p->next.load();
            delete p;
            p = next;
        }
    }

    void push(int value) {
        Node* fresh = new Node(value);
        for (;;) {
            Node* t = tail_.load();
            Node* next = t->next.load();
            if (t != tail_.load()) continue;
            if (next) {
                tail_.compare_exchange_strong(t, next);
            } else if (t->next.compare_exchange_strong(next, fresh)) {
                tail_.compare_exchange_strong(t, fresh);
                return;
            }
        }
    }

    bool try_pop(int& value) {
        for (;;) {
            Node* h = head_.load();
            Node* t = tail_.load();
            Node* next = h->next.load();
            if (h != head_.load()) continue;
            if (h == t) {
                if (!next) return false;
                tail_.compare_exchange_strong(t, next);
            } else if (head_.compare_exchange_strong(h, next)) {
                value = next->value;
                return true;
            }
        }
    }
};

bool run_case() {
    BatchQueue q;
    int value = 0;
    if (q.try_pop(value)) return false;
    q.push(5);
    q.push(7);
    if (!q.try_pop(value) || value != 5 || !q.try_pop(value)
        || value != 7 || q.try_pop(value)) return false;

    auto produce = [&](int base) {
        for (int i = 0; i < 64; ++i) q.push(base + i);
    };
    auto drain = [&] {
        std::vector<int> out;
        int item;
        while (q.try_pop(item)) out.push_back(item);
        return out;
    };
    auto a = std::async(std::launch::async, produce, 0);
    auto b = std::async(std::launch::async, produce, 64);
    auto first = std::async(std::launch::async, drain);
    auto items = drain();
    a.get();
    b.get();
    auto rest = first.get();
    items.insert(items.end(), rest.begin(), rest.end());
    while (q.try_pop(value)) items.push_back(value);
    std::sort(items.begin(), items.end());
    if (items.size() != 128) return false;
    for (int i = 0; i < 128; ++i) if (items[i] != i) return false;
    return true;
}

int main() { return !run_case(); }
```

**Trace the result**

Suppose a producer links 5 to the first sentinel and pauses. Head still equals tail. A consumer sees the successor, advances the tail, then retries the pop. The single-thread check verifies FIFO order for 5 and 7. Consumers in the concurrent phase can observe a temporarily empty queue. A final drain after production lets us verify all 128 items exactly once.

## II. Real-world case - MSVC STL `<atomic>`

[atomic · L2207-L2210](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L2207-L2210) (abridged, with internal macros and names from the repository snapshot).

```cpp
    bool compare_exchange_strong(
        _Ty& _Expected, const _Ty _Desired, const memory_order _Success, const memory_order _Failure) noexcept {
        return this->compare_exchange_strong(_Expected, _Desired, _Combine_cas_memory_orders(_Success, _Failure));
    }
```

CAS takes the expected value by reference. After a failed link update, reload the related pointers. Pairing a newly observed tail with an old successor could invalidate the update. The library’s internal merging of orders does not change this condition.

## III. Caveats

Keep the entire chain reachable from the original sentinel until all threads finish. Storage grows with cumulative enqueues and node addresses are never recycled during use. If pointer atomics are lock-free, the link algorithm gives system-wide progress with possible individual starvation. Allocation can block or throw, so the complete `push` has no lock-free guarantee.

## IV. Practice

- 0 - [Fill the desired values for helping the tail, linking a new node and advancing the sentinel.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/18-lock-free-queue/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/18-lock-free-queue/0.cpp`

```bash
d2x checker concurrency-18-lock-free-queue-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Only C++11 is required here. Production designs must handle [address reuse](./19-aba-reclamation.md) and [reclamation](./20-hazard-pointers.md). A traversal must protect every node it still needs to access.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
