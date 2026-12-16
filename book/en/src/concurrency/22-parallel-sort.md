<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/22-parallel-sort.html
[English]: ./22-parallel-sort.html

# Parallel merge sort with a worker budget

Use C++11 `std::async` to implement task partitioning from Chapter 8. Split an integer range into disjoint halves, sort independently, then wait and merge.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/algorithm/inplace_merge) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/22-parallel-sort.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/22-parallel-sort/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Creating two threads per recursive call can exhaust resources even for a few hundred elements. Concatenating two sorted halves can still produce `[1, 5, 2, 4]`. We need both a concurrency limit and a well-timed merge.

## I. Basic usage and scenarios

1. Count the caller in the budget. Budgets 0 and 1 both select a serial sort. Call `std::sort` directly for ranges of at most 32 elements too.
2. Split into `[first, mid)` and `[mid, last)`. Launch the left half and sort the right on the caller. The workers modify disjoint integers and leave the container structure unchanged.
3. `left.get()` waits for completion and propagates exceptions. Only then are both halves sorted, as required by `std::inplace_merge`.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <future>
#include <initializer_list>
#include <vector>

using Position = std::vector<int>::iterator;

void parallel_sort(Position first, Position last, unsigned budget) {
    const auto n = last - first;
    if (budget < 2 || n <= 32) {
        std::sort(first, last);
        return;
    }
    const auto mid = first + n / 2;
    const unsigned left_budget = budget / 2;
    auto left = std::async(std::launch::async, [=] {
        parallel_sort(first, mid, left_budget);
    });
    parallel_sort(mid, last, budget - left_budget);
    left.get();
    std::inplace_merge(first, mid, last);
}

bool run_case() {
    for (int n : {0, 1, 32, 33, 257}) {
        std::vector<int> input;
        for (int i = n; i > 0; --i) input.push_back(i % 17 - 8);
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        for (unsigned budget : {0u, 1u, 3u, 4u}) {
            auto values = input;
            parallel_sort(values.begin(), values.end(), budget);
            if (values != expected) return false;
        }
    }
    return true;
}

int main() { return !run_case(); }
```

**Trace the result**

With 257 items and a budget of 3 the left 128 get 1 worker and the right 129 get 2. The latter can split again into 64 and 65. At most three workers participate at once. Compare the entire output against a serial sort, including empty ranges, both sides of the cutoff, negatives and duplicates.

## II. Real-world case - MSVC STL `<execution>`

[execution · L2980-L2989](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/execution#L2980-L2989) (abridged, with internal macros and names from the repository snapshot).

```cpp
                const size_t _Mid       = _Base + _Visitor._Shift;
                const size_t _End       = _Mid + _Visitor._Shift;
                const auto _Base_offset = _Team._Get_chunk_offset(_Base);
                const auto _Mid_offset  = _Team._Get_chunk_offset(_Mid);
                const auto _End_offset  = _Team._Get_chunk_offset(_End);
                const auto _Temp_range  = _Temp_buf._Get_temp_buffer_for_chunk_range(_Base, _End);
                _STD _Buffered_inplace_merge_unchecked(_Basis._Get_first(_Base, _Base_offset),
                    _Basis._Get_first(_Mid, _Mid_offset), _Basis._Get_first(_End, _End_offset),
                    _Mid_offset - _Base_offset, _End_offset - _Mid_offset, _Temp_range.first, _Temp_range.second,
                    _Pred);
```

This parallel merge branch also computes a beginning, middle and end and passes available temporary storage to an internal merge function. Auxiliary space can affect cost. The word `inplace` refers to where the result is written.

## III. Caveats

A cutoff of 32 lets a small example exercise both paths. Measure it for real workloads. Serial merging and buffer allocation still cost time. The underlying `std::sort` is unstable. An async launch can fail and an exception can leave the input partially modified.

## IV. Practice

- 0 - [Compute the midpoint, allocate the remaining budget and merge adjacent sorted ranges after async completion.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/22-parallel-sort/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/22-parallel-sort/0.cpp`

```bash
d2x checker concurrency-22-parallel-sort-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 added [execution policies](./09-parallel-algorithms.md) to standard sorting algorithms. A policy does not guarantee a particular number of threads.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
