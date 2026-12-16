<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/19-aba-reclamation.html
[English]: ./19-aba-reclamation.html

# Reproducing ABA and tagging a head

Use C++11 atomics and a future to fix a tricky interleaving from Chapter 7. Stable array indices stand for nodes, so even the deliberately incorrect successful CAS involves no dangling pointer.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/19-aba-reclamation.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/19-aba-reclamation/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

The initial chain is A → B → C. A reader planning to pop A saves B as its successor. Another thread pops A and B and pushes A again. The chain is now A → C. Comparing A alone can bring a removed B back.

## I. Basic usage and scenarios

| Event | Plain head | Tagged head |
| --- | --- | --- |
| Reader takes snapshot | A | (0, A) |
| Pop A | B | (1, B) |
| Pop B | C | (2, C) |
| Push A again | A | (3, A) |
| Try the old pop | Incorrectly writes B | Rejects, reports (3, A) |

The low two bits encode empty, A, B or C. Higher bits record a generation. Each model has its own head. Waiting on `get()` orders the main thread’s reads of `next` around the change without a timing guess.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>

unsigned packed(unsigned generation, unsigned id) {
    return (generation << 2) | id;
}

bool run_case() {
    const unsigned a = 1, b = 2, c = 3;
    unsigned next[] = {0, b, c, 0};
    std::atomic<unsigned> plain{a}, tagged{packed(0, a)};
    unsigned old = plain.load();
    unsigned snapshot = tagged.load();
    const unsigned stale = next[old];

    auto change = std::async(std::launch::async, [&] {
        plain.store(b);
        tagged.store(packed(1, b));
        plain.store(c);
        tagged.store(packed(2, c));
        next[a] = c;
        plain.store(a);
        tagged.store(packed(3, a));
    });
    change.get();

    const bool accepted = plain.compare_exchange_strong(old, stale);
    const bool rejected = !tagged.compare_exchange_strong(
        snapshot, packed(1, stale));
    if (!accepted || plain.load() != b || !rejected
        || snapshot != packed(3, a)) return false;
    const unsigned current = snapshot & 3u;
    const unsigned generation = snapshot >> 2;
    const unsigned desired = packed(generation + 1, next[current]);
    return tagged.compare_exchange_strong(snapshot, desired)
        && tagged.load() == packed(4, c);
}

int main() { return !run_case(); }
```

**Trace the result**

The plain CAS restores B. The check deliberately expects this incorrect update. The tagged CAS writes the current value to `snapshot`. Decode the head again, read its current successor C and advance the generation to 4 for a valid pop.

## II. Real-world case - MSVC STL `<atomic>`

[atomic · L744-L751](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L744-L751) (abridged, with internal macros and names from the repository snapshot).

```cpp
        _ATOMIC_CHOOSE_INTRINSIC(static_cast<unsigned int>(_Order), _Prev_bytes, _InterlockedCompareExchange8,
            _STD _Atomic_address_as<char>(_Storage), _STD _Bit_cast<char>(_Desired), _Expected_bytes);
        if (_Prev_bytes == _Expected_bytes) {
            return true;
        }

        reinterpret_cast<char&>(_Expected) = _Prev_bytes;
        return false;
```

This branch compares the expected and current bit patterns. Even default sequential consistency gives the algorithm no record of changes between equal observations. Internal macros perform the platform-specific atomic operation.

## III. Caveats

A finite generation can wrap. Bound the number of updates during the lifetime of a snapshot. Compare the head and generation in one atomic operation. A tag cannot revive freed storage, so protect the node before reading its successor. Conversely, reinserting a live node can cause logical ABA even with no deallocation.

## IV. Practice

- 0 - [Pack a generation and a two-bit index, decode the observed index after failure and retry with a new generation.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/19-aba-reclamation/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/19-aba-reclamation/0.cpp`

```bash
d2x checker concurrency-19-aba-reclamation-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++11 CAS suffices for this experiment. Compare the lifetime guarantees of [batch reclamation](./17-lock-free-stack.md) and [hazard pointers](./20-hazard-pointers.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
