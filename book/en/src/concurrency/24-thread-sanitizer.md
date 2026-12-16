<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/24-thread-sanitizer.html
[English]: ./24-thread-sanitizer.html

# ThreadSanitizer lab for a concurrent ledger

Two workers record 1,000 entries of three units each. A C++11 mutex protects each entry. Compare dynamic diagnostics and application assertions.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/lock_guard) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/24-thread-sanitizer.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/24-thread-sanitizer/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Two independent locks can protect each field and still return a count and a total from different updates. ThreadSanitizer tracks conflicting accesses without synchronization. It cannot infer the price of an entry.

## I. Basic usage and scenarios

List every shared location and its readers and writers. Hold the same lock across both writes and across the copy. Both async handles expire before the ledger even if the second launch fails.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <future>
#include <utility>
#include <type_traits>

class Ledger {
    mutable std::mutex gate;
    int count = 0;
    int total = 0;
public:
    void add(int amount) {
        std::lock_guard<std::mutex> guard(gate);
        static_assert(std::is_same<decltype(guard),
                      std::lock_guard<std::mutex>>::value, "lock every update");
        ++count;
        total += amount;
    }
    std::pair<int, int> snapshot() const {
        std::lock_guard<std::mutex> guard(gate);
        static_assert(std::is_same<decltype(guard),
                      std::lock_guard<std::mutex>>::value, "lock the whole snapshot");
        return {count, total};
    }
};

bool run_case() {
    Ledger ledger;
    auto write = [&] {
        for (int i = 0; i < 1000; ++i) ledger.add(3);
    };
    auto first = std::async(std::launch::async, write);
    auto second = std::async(std::launch::async, write);
    bool coherent = true;
    for (int i = 0; i < 200; ++i) {
        auto s = ledger.snapshot();
        if (s.second != 3 * s.first) coherent = false;
    }
    first.get();
    second.get();
    return coherent && ledger.snapshot() == std::make_pair(2000, 6000);
}

int main() { return !run_case(); }
```

**Trace the result**

Intermediate snapshots may show zero or the final value. Check the ratio every time and also verify the exact final total after both futures complete.

### Run from the repository root

The checker extracts runnable concurrency and project cases, probes the runtime, and builds with `-g -O1 -fno-omit-frame-pointer -fsanitize=thread`. Find `24-thread-sanitizer` in the report. Generated source line numbers start at the first include.

```bash
CXX=clang++ python3 scripts/ci/doc-examples.py --tsan --jobs 2 --report target/tsan.json
```

**Control experiment**  Change only the addition to `total += amount + 1` in an isolated copy, retaining both guards. Expect exit code 1 and a final total of 8,000. TSan may remain silent. Restore the expression and retest. Install the matching sanitizer runtime if the probe fails.

## II. Real-world case - MSVC STL `<mutex>`

[mutex · L433-L442](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/mutex#L433-L442) (abridged, with internal macros and names from the repository snapshot).

```cpp
    explicit lock_guard(_Mutex& _Mtx) : _MyMutex(_Mtx) { // construct and lock
        _MyMutex.lock();
    }

    lock_guard(_Mutex& _Mtx, adopt_lock_t) noexcept // strengthened
        : _MyMutex(_Mtx) {} // construct but don't lock

    ~lock_guard() noexcept {
        _MyMutex.unlock();
    }
```

The guard acquires at construction and releases at destruction. In a stack trace, check that readers and writers use the same mutex instance.

## III. Caveats

Read both conflicting stacks, identify the shared address and locate the missing synchronization. Rerun after the change. A clean trace covers executed paths only. Compare the [logical race](./10-testing-debugging.md).

## IV. Practice

- 0 - [Use scoped guards on both paths. Check coherence and the final count.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/24-thread-sanitizer/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/24-thread-sanitizer/0.cpp`

```bash
d2x checker concurrency-24-thread-sanitizer-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

The protocol uses C++11. TSan is a toolchain feature. Apply the same checks to [async logging](../projects/05-async-logger.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
