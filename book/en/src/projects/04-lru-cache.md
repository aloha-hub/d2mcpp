<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/04-lru-cache.html
[English]: ./04-lru-cache.html

# Build a concurrent LRU cache with bounded eviction

Combine a list and a hash table into a fixed-capacity least recently used cache. A C++11 mutex protects both structures. C++17 `optional` distinguishes a miss from a cached zero.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/list/splice) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/04-lru-cache.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/04-lru-cache/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

At capacity two, insert 1 and 2, then read 1. Inserting 3 should evict 2. Reads influence eviction. Two readers updating the list under shared locks would race.

## I. Basic usage and scenarios

**Draw the invariant.** The front holds the most recently used entry. Each indexed key points to one node and every node has an index entry. Restore both conditions and the capacity limit before unlocking.

**Order the mutations.** On hits and overwrites, same-list `splice` keeps iterators valid. For a new key create the node first and undo it if indexing throws. Only then evict the oldest node.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <future>
#include <list>
#include <mutex>
#include <shared_mutex>
#include <optional>
#include <unordered_map>
#include <utility>

class LruCache {
    using Entries = std::list<std::pair<int, int>>;
    const std::size_t capacity;
    Entries recent;
    std::unordered_map<int, Entries::iterator> index;
    mutable std::shared_mutex mutex;

    void promote(Entries::iterator it) {
        recent.splice(recent.begin(), recent, it);
    }
public:
    explicit LruCache(std::size_t n) : capacity(n) {}

    std::optional<int> peek(int key) const {
        std::shared_lock lock(mutex);
        auto found = index.find(key);
        if (found == index.end()) return std::nullopt;
        return found->second->second;
    }
    std::optional<int> get(int key) {
        std::lock_guard lock(mutex);
        auto found = index.find(key);
        if (found == index.end()) return std::nullopt;
        promote(found->second);
        return found->second->second;
    }
    void put(int key, int value) {
        std::lock_guard lock(mutex);
        if (!capacity) return;
        if (auto found = index.find(key); found != index.end()) {
            found->second->second = value;
            promote(found->second);
            return;
        }
        recent.emplace_front(key, value);
        try {
            index.emplace(key, recent.begin());
        } catch (...) {
            recent.pop_front();
            throw;
        }
        if (recent.size() > capacity) {
            index.erase(recent.back().first);
            recent.pop_back();
        }
    }
};

bool run_case() {
    LruCache disabled(0);
    disabled.put(1, 10);
    if (disabled.get(1)) return false;
    LruCache cache(2);
    cache.put(1, 10);
    cache.put(2, 20);
    auto saved = cache.get(1);
    if (cache.peek(2) != 20) return false;
    cache.put(3, 30);
    if (cache.peek(2)) return false;
    if (cache.get(2) || saved != 10) return false;
    cache.put(1, 11);
    cache.put(4, 40);
    if (cache.get(3) || cache.get(1) != 11 || saved != 10) return false;

    auto update = [&](int key) {
        for (int i = 0; i < 100; ++i) {
            cache.put(key, i);
            if (cache.peek(key) != i || cache.get(key) != i) return false;
        }
        return true;
    };
    auto first = std::async(std::launch::async, update, 1);
    auto second = std::async(std::launch::async, update, 4);
    return first.get() && second.get() && cache.get(1) == 99 && cache.get(4) == 99;
}

int main() { return !run_case(); }
```

**Trace the result**

From newest to oldest, the order is [1, 2] after reading 1, [3, 1] after inserting 3, [1, 3] after overwriting 1 and [4, 1] after inserting 4. The snapshot `saved` stays at 10. Two asynchronous tasks update separate resident keys. Both finish at 99 regardless of which task last acquired the lock.

## II. Real-world case - MSVC STL `<list>`

[list · L1559-L1563](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/list#L1559-L1563) (abridged, with internal macros and names from the repository snapshot).

```cpp
        const auto _ULast = _UFirst->_Next;
        if (this != _STD addressof(_Right) || (_UWhere != _UFirst && _UWhere != _ULast)) {
            _Splice(_UWhere, _Right, _UFirst, _ULast, 1);
        }
    }
```

A same-list move can skip relinking when the insertion point is the node itself or its successor. Repeated hits on the front need no extra branch in our code.

## III. Caveats

Capacity zero always misses. Returning an integer copy avoids exposing a reference that could be evicted after unlock. Hash operations average constant time and can degrade to linear time. A shared lock permits simultaneous peek calls. Both get and put take exclusive ownership because they change the order. One concurrent workload cannot prove safety for all schedules.

## IV. Practice

- 0 - [Promote hits with splice, maintain the index and evict the least recently used key.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/04-lru-cache/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/04-lru-cache/0.cpp`

```bash
d2x checker projects-04-lru-cache-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review [shared data](../concurrency/02-shared-data.md). Replace `peek(2)` with `get(2)`. Inserting 3 will evict 1 instead of 2.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
