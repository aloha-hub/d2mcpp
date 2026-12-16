<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp14/10-shared-lock.html
[English]: ./10-shared-lock.html

# Consistent snapshots with shared_lock

C++14 shared_timed_mutex and shared_lock allow concurrent readers of a version and price. See concurrency Chapter 3 and Item 16.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/shared_lock) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/10-shared-lock.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/10-shared-lock/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Two independent atomic loads could straddle an update. The invariant spans both fields.

## I. Basic usage and scenarios

Copy both values under a shared lock. mutable permits locking inside a const method. Update both under exclusive ownership.

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <type_traits>
#include <mutex>
#include <shared_mutex>
#include <future>
#include <utility>

class Quote {
    mutable std::shared_timed_mutex gate;
    int version = 0;
    int price = 0;
public:
    void update(int p) {
        std::unique_lock<std::shared_timed_mutex> lock(gate);
        static_assert(std::is_same<decltype(lock),
                      std::unique_lock<std::shared_timed_mutex>>::value,
                      "update requires unique_lock");
        ++version;
        price = p;
    }
    std::pair<int, int> read() const {
        std::shared_lock<std::shared_timed_mutex> lock(gate);
        static_assert(std::is_same<decltype(lock),
                      std::shared_lock<std::shared_timed_mutex>>::value,
                      "read requires shared_lock");
        return {version, price};
    }
};

bool run_case() {
    Quote q;
    q.update(10);
    auto f = std::async(std::launch::async, [&] { return q.read(); });
    q.update(20);
    auto s = f.get();
    return (s == std::make_pair(1, 10) || s == std::make_pair(2, 20))
        && q.read() == std::make_pair(2, 20);
}

int main() { return !run_case(); }
```

**Check**　Two exclusive locks can still return valid prices. The assertions check reader and writer modes independently of scheduling.

**Trace the result**

The asynchronous read may return (1,10) or (2,20). After the second update the final read must return (2,20).

## II. Real-world case - MSVC STL `<shared_mutex>`

[shared_mutex · L215-L218](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/shared_mutex#L215-L218) (abridged, with internal macros and names from the repository snapshot).

```cpp
    _NODISCARD_LOCK explicit shared_lock(mutex_type& _Mtx)
        : _Pmtx(_STD addressof(_Mtx)), _Owns(true) { // construct with mutex and lock shared
        _Mtx.lock_shared();
    }
```

This constructor calls lock_shared. The guard chooses a mode and releases it at scope exit.

## III. Caveats

Never leak a reference to protected state. To fill a missing entry release the read lock, take exclusive ownership and check again. Benchmark against a mutex.

## IV. Practice

- 0 - [Acquire shared ownership to read and exclusive ownership to update.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/10-shared-lock/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp14/tests/10-shared-lock/0.cpp`

```bash
d2x checker cpp14-10-shared-lock-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 adds shared_mutex without timed operations. See [invariants](../concurrency/02-shared-data.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
