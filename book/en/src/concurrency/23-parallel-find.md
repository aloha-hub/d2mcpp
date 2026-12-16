<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/23-parallel-find.html
[English]: ./23-parallel-find.html

# Parallel find and the earliest match

Chapter 8 considers parallel search. Combine C++11 futures and an atomic index to preserve the ordering semantics of `std::find`, returning the leftmost match even with duplicates.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/algorithm/find) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/23-parallel-find.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/23-parallel-find/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

The second half might find 7 first. Setting a global stop flag could then hide an earlier 7 in the unfinished first half. A known hit only rules out the work to its right.

## I. Basic usage and scenarios

Partition the input into contiguous ranges. The last takes any remainder. Start `best` at the length `n` to denote no match. Each worker scans from left to right. An index below the current upper bound can still improve the result. On a hit, compute an atomic minimum with CAS and reconsider the refreshed `limit` on failure.

The caller searches the first block. Capture the other blocks’ bounds by value. Wait for all futures so unfinished work on the left can still improve the answer.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <future>
#include <initializer_list>
#include <vector>

void search_block(const std::vector<int>& values, int target,
                  std::size_t begin, std::size_t end,
                  std::atomic<std::size_t>& best) {
    for (auto i = begin; i < end; ++i) {
        auto limit = best.load(std::memory_order_relaxed);
        if (i >= limit) break;
        if (values[i] != target) continue;
        while (i < limit && !best.compare_exchange_weak(
                limit, i, std::memory_order_relaxed)) {}
        break;
    }
}

std::size_t parallel_find(const std::vector<int>& values, int target,
                          std::size_t workers) {
    const auto n = values.size();
    if (!n) return 0;
    workers = std::min(n, std::max<std::size_t>(1, workers));
    const auto width = n / workers;
    std::atomic<std::size_t> best{n};
    std::vector<std::future<void>> tasks;
    for (std::size_t k = 1; k < workers; ++k) {
        const auto first = k * width;
        const auto last = k + 1 == workers ? n : first + width;
        tasks.push_back(std::async(std::launch::async, [&, first, last] {
            search_block(values, target, first, last, best);
        }));
    }
    search_block(values, target, 0, width, best);
    for (auto& task : tasks) task.get();
    return best.load(std::memory_order_relaxed);
}

bool run_case() {
    const std::vector<int> values{5, 7, 3, 2, 7, 4, 7, 9};
    std::atomic<std::size_t> best{values.size()};
    search_block(values, 7, 4, 8, best);
    if (best.load() != 4) return false;
    search_block(values, 7, 0, 4, best);
    if (best.load() != 1 || parallel_find({}, 7, 3) != 0) return false;
    for (int key : {5, 7, 9, -1}) {
        const auto pos = std::find(values.begin(), values.end(), key);
        const auto index = static_cast<std::size_t>(pos - values.begin());
        for (auto workers : {0u, 1u, 3u, 10u})
            if (parallel_find(values, key, workers) != index) return false;
    }
    return true;
}

int main() { return !run_case(); }
```

**Trace the result**

Running the second half first lowers the bound from 8 to 4. The first half then lowers it to 1. This fixed reverse order catches a first-reporter-wins bug. The parallel checks compare with serial `std::find` for the first item, duplicates, final item, misses and more workers than elements.

## II. Real-world case - MSVC STL `<execution>`

[execution · L408-L412](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/execution#L408-L412) (abridged, with internal macros and names from the repository snapshot).

```cpp
    void _Imbue(size_t, const _Ty _Local_result) { // atomically sets the result to min(result, _Local_result)
        _Ty _Expected{_Last};
        while (!_Result.compare_exchange_weak(_Expected, _Local_result) && _Expected > _Local_result) { // keep trying
        }
    }
```

This library results collector also accepts only smaller candidates. A failed CAS refreshes `_Expected`. A worker can still submit an earlier position after another worker has reported a match. Ignore the implementation-specific names.

## III. Caveats

Only a decreasing result index is shared for updates. Input is read-only. A relaxed load of a larger stale bound costs extra work, and futures synchronize completion before return. Publishing additional ordinary data requires a fresh synchronization argument. Choose a sensible worker budget since the input itself can be large.

## IV. Practice

- 0 - [Complete the pruning condition and atomic minimum so duplicates select the smallest index.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/23-parallel-find/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/23-parallel-find/0.cpp`

```bash
d2x checker concurrency-23-parallel-find-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 offers `std::find` with an [execution policy](./09-parallel-algorithms.md). Compare [parallel sorting](./22-parallel-sort.md) and ask which results require all workers to finish.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
