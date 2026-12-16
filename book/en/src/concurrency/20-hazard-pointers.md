<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/20-hazard-pointers.html
[English]: ./20-hazard-pointers.html

# Hazard pointers and deferred reclamation

Use C++11 atomic operations and RAII to demonstrate the hazard pointer protocol from Chapter 7. A writer can replace a snapshot and reclaim other old versions while one reader holds a guard.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/load) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/20-hazard-pointers.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/20-hazard-pointers/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A writer might free an object between a reader loading its address and dereferencing it. Publishing a hazard alone also leaves a gap. The writer could already have finished scanning.

## I. Basic usage and scenarios

1. Load a candidate, publish it in an exclusive hazard slot, then reload the source. Retry on mismatch. Dereference only after validation. The guard clears the slot on scope exit.
2. The writer retains ownership of the old object and publishes the new address. One writer serializes `replace` and `scan`. The scan destroys only unprotected retired objects.
3. All protocol atomics are sequentially consistent. If validation still observes the old object, publication of the hazard precedes removal and scanning. If scanning beats publication, validation must confirm the currently published object again.

This example requires `std::uintptr_t`. Keep candidate addresses as integers and reconstruct a pointer only from the second, validated load. This avoids manipulating a potentially invalid pointer during the gap.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <future>
#include <memory>
#include <utility>
#include <vector>

class Snapshot {
    using Address = std::uintptr_t;
    std::unique_ptr<int> live_;
    std::vector<std::unique_ptr<int>> retired_;
    std::atomic<Address> source_;
    std::atomic<Address> hazard_{reinterpret_cast<Address>(static_cast<int*>(nullptr))};
public:
    explicit Snapshot(int value)
        : live_(new int(value)), source_(reinterpret_cast<Address>(live_.get())) {}

    class Guard {
        Snapshot& owner_;
        int* ptr_;
    public:
        explicit Guard(Snapshot& owner) : owner_(owner) {
            for (;;) {
                const Address candidate = owner_.source_.load();
                owner_.hazard_.store(candidate);
                const Address checked = owner_.source_.load();
                if (checked == candidate) {
                    ptr_ = reinterpret_cast<int*>(checked);
                    return;
                }
            }
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        int read() const { return *ptr_; }
        ~Guard() {
            owner_.hazard_.store(reinterpret_cast<Address>(static_cast<int*>(nullptr)));
        }
    };

    void replace(int value) {
        std::unique_ptr<int> fresh(new int(value));
        retired_.push_back(std::move(live_));
        live_ = std::move(fresh);
        source_.store(reinterpret_cast<Address>(live_.get()));
    }

    std::size_t scan() {
        const Address pinned = hazard_.load();
        const auto before = retired_.size();
        auto end = std::remove_if(retired_.begin(), retired_.end(),
            [pinned](const std::unique_ptr<int>& p) {
                return reinterpret_cast<Address>(p.get()) != pinned;
            });
        retired_.erase(end, retired_.end());
        return before - retired_.size();
    }
};

bool run_case() {
    Snapshot data(7);
    {
        Snapshot::Guard reader(data);
        auto writer = std::async(std::launch::async, [&] {
            data.replace(8);
            data.replace(9);
            return data.scan();
        });
        if (writer.get() != 1 || reader.read() != 7) return false;
    }
    if (data.scan() != 1 || data.scan() != 0) return false;
    Snapshot::Guard latest(data);
    return latest.read() == 9;
}

int main() { return !run_case(); }
```

**Trace the result**

The reader protects 7. The writer publishes 8, then 9. Only 8 can be destroyed on the first scan. The reader still gets 7. Once its guard leaves scope the second scan can destroy 7. A third scan finds nothing. A new reader gets 9.

## II. Real-world case - MSVC STL `<memory>`

[memory · L1181-L1192](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L1181-L1192) (abridged, with internal macros and names from the repository snapshot).

```cpp
    void _Decref() noexcept { // decrement use count
        if (_MT_DECR(_Uses) == 0) {
            _Destroy();
            _Decwref();
        }
    }

    void _Decwref() noexcept { // decrement weak reference count
        if (_MT_DECR(_Weaks) == 0) {
            _Delete_this();
        }
    }
```

As an alternative, `shared_ptr` uses counts to decide when to destroy the object and the control block. Hazard pointers move that decision to a scanner. This excerpt shows the counting path. The implementation names are incidental.

## III. Caveats

Allow one active `Guard` at a time, including on the same thread. Multiple readers need separate slots and a scan across all slots. Protection preserves lifetime. It cannot synchronize concurrent mutation of the payload or prevent reinsertion of the same live node. End all access before destroying the container.

## IV. Practice

- 0 - [Publish the candidate, validate the source again and reclaim only unprotected retired objects.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/20-hazard-pointers/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/20-hazard-pointers/0.cpp`

```bash
d2x checker concurrency-20-hazard-pointers-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

This teaching implementation targets C++11. The [C++26 hazard pointer interface](https://eel.is/c++draft/saferecl.hp) supplies protection and retirement operations. Compare [generation tags](./19-aba-reclamation.md) to distinguish logical ABA from use after free.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
