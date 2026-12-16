<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/08-tag-dispatch.html
[English]: ./08-tag-dispatch.html

# Dispatch by Iterator Category

Array pointers support subtraction. List iterators need a walk. Iterator tags date to C++98. A C++11 type alias helps us pass the category to overload resolution.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/iterator/iterator_tags) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/08-tag-dispatch.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/08-tag-dispatch/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

An ordinary runtime branch requires both implementations to compile. Subtracting list iterators would fail before execution. Separate function templates let the compiler instantiate just the selected body.

## I. Basic usage and scenarios

The two-argument entry point obtains the category from `iterator_traits` and supplies an empty tag as the third argument. The input version counts increments. The random-access version subtracts. A flag makes the chosen path observable.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <iterator>
#include <list>
#include <cstddef>

struct Distance {
    std::ptrdiff_t count;
    bool jumped;
};

template<class It>
Distance measure(It first, It last, std::input_iterator_tag) {
    std::ptrdiff_t n = 0;
    while (first != last) {
        ++first;
        ++n;
    }
    return {n, false};
}

template<class It>
Distance measure(It first, It last, std::random_access_iterator_tag) {
    return {last - first, true};
}

template<class It>
Distance measure(It first, It last) {
    using Tag = typename std::iterator_traits<It>::iterator_category;
    return measure(first, last, Tag{});
}

bool run_case() {
    int a[] = {2, 4, 6};
    std::list<int> b{1, 3};
    auto fast = measure(a, a + 3);
    auto slow = measure(b.begin(), b.end());
    auto empty = measure(b.end(), b.end());
    return fast.jumped && fast.count == 3 && !slow.jumped && slow.count == 2
        && !empty.jumped && empty.count == 0;
}

int main() { return !run_case(); }
```

**Trace the result**

Pointers get an exact match for random access. A list's bidirectional tag converts to the input tag, selecting the loop. An empty range takes zero increments.

## II. Real-world case - MSVC STL `<__msvc_iter_core.hpp>`

[__msvc_iter_core.hpp · L46-L54](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/__msvc_iter_core.hpp#L46-L54) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD struct input_iterator_tag {};

_EXPORT_STD struct output_iterator_tag {};

_EXPORT_STD struct forward_iterator_tag : input_iterator_tag {};

_EXPORT_STD struct bidirectional_iterator_tag : forward_iterator_tag {};

_EXPORT_STD struct random_access_iterator_tag : bidirectional_iterator_tag {};
```

Follow the inheritance chain from `bidirectional_iterator_tag` through `forward_iterator_tag` to `input_iterator_tag`. Implicit conversion cannot go the other way, so the list avoids the subtraction overload.

## III. Caveats

Assume one valid range with a reachable endpoint and a distance representable by `ptrdiff_t`. General libraries usually return the iterator's `difference_type`. Measuring a single-pass input iterator can consume input.

## IV. Practice

- 0 - [Extract the iterator category, pass a tag object and complete the random-access path.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/08-tag-dispatch/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/08-tag-dispatch/0.cpp`

```bash
d2x checker templates-08-tag-dispatch-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare [Boolean tags](../cpp11/46-tag-dispatch.md). C++17 [if constexpr](../cpp17/01-if-constexpr.md) allows selection inside a single function body.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
