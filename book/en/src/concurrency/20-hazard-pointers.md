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

## Advanced lab · Two readers share a retirement list

Use positive IDs that are never reused in place of real addresses. Zero denotes an empty slot. A scan reports the IDs eligible for destruction. Premature reclamation now yields a set mismatch that is safe to observe. Each reader chooses a fixed slot and uses CAS to claim it if empty. An unsuccessful claimant must leave the existing record intact.

| Action | Slot 0 | Slot 1 | Eligible on scan |
| --- | --- | --- | --- |
| A protects 1, writer publishes 2 | 1 | Empty | None |
| B arrives late, attempts to protect 1, fails revalidation | 1 | Empty | None |
| B protects 2, writer publishes 3 then 4 | 1 | 2 | 3 |
| B leaves | 1 | Empty | 2 |
| A leaves | Empty | Empty | 1 |

Name the quantifier first. A match in **any** slot keeps the ID alive. Removal requires a mismatch in **every** slot. Finally let both slots point to 4 and verify that protection survives the release of just one.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>
#include <set>

class Pins {
    std::atomic<unsigned> source_{1}, first_{0}, second_{0};
    std::set<unsigned> retired_;
public:
    unsigned candidate() const { return source_.load(); }

    class Guard {
        std::atomic<unsigned>& slot_;
        bool active_ = false;
    public:
        Guard(Pins& pins, bool second, unsigned id)
            : slot_(second ? pins.second_ : pins.first_) {
            unsigned empty = 0;
            if (!id || !slot_.compare_exchange_strong(empty, id)) return;
            if (pins.candidate() == id) active_ = true;
            else slot_.store(0);
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        bool active() const { return active_; }
        ~Guard() { if (active_) slot_.store(0); }
    };

    void replace(unsigned fresh) {
        retired_.insert(candidate());
        source_.store(fresh);
    }

    std::set<unsigned> scan() {
        const unsigned a = first_.load(), b = second_.load();
        std::set<unsigned> freed;
        for (unsigned id : retired_)
            if (id != a && id != b) freed.insert(id);
        for (unsigned id : freed) retired_.erase(id);
        return freed;
    }
};

bool run_case() {
    using Guard = Pins::Guard;
    using IDs = std::set<unsigned>;
    Pins p;
    const unsigned stale = p.candidate();
    {
        Guard a(p, false, stale);
        if (!a.active()) return false;
        {
            Guard duplicate(p, false, stale);
            if (duplicate.active()) return false;
        }
        p.replace(2);
        Guard late(p, true, stale);
        if (late.active()) return false;
        {
            Guard b(p, true, p.candidate());
            if (!b.active()) return false;
            auto writer = std::async(std::launch::async, [&] {
                p.replace(3);
                p.replace(4);
                return p.scan();
            });
            if (writer.get() != IDs{3}) return false;
        }
        if (p.scan() != IDs{2}) return false;
    }
    if (p.scan() != IDs{1} || !p.scan().empty()) return false;
    {
        Guard left(p, false, 4);
        {
            Guard right(p, true, 4);
            if (!left.active() || !right.active()) return false;
            p.replace(5);
        }
        if (!p.scan().empty()) return false;
    }
    return p.scan() == IDs{4};
}

int main() { return !run_case(); }
```

**Locate the first bad set.** If 1 appears in the first scan, the failed duplicate claimant may have cleared A's record on destruction. If B cannot reclaim slot 1, check whether failed revalidation immediately undoes publication. The `late` object remains in scope, so destructor cleanup would come too late.

This guard attempts once. The caller reloads the source for a retry. A valid guard stays in its slot until after the last access. Under the default sequentially consistent ordering, if validation succeeds before replacement, a subsequent scan sees the protection while it remains in force. The slot loads need not be simultaneous, but readers must never migrate between slots while protected. Only one writer operates on the retired set at a time, with `get()` handing that role back.

## IV. Practice

- 0 - [Publish the candidate, validate the source again and reclaim only unprotected retired objects.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/20-hazard-pointers/0.cpp)
- 1 - [Recheck the candidate, clear only owned slots and retain every ID protected by either reader.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/20-hazard-pointers/1.cpp)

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
