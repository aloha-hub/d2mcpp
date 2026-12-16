<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/16-compile-time-computation.html
[English]: ./16-compile-time-computation.html

# Computing Column Offsets at Compile Time

Where does each field of a fixed-width record start? C++14 allowed loops in `constexpr` functions. C++17 made mutable `std::array` subscripting available during constant evaluation, letting us build a table of offsets.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/constexpr) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/16-compile-time-computation.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/16-compile-time-computation/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Start at zero. The end of one column is the beginning of the next. Keeping the final endpoint gives the total record width directly.

## I. Basic usage and scenarios

Expand the widths into an array, then accumulate from the front. Column `i` occupies the half-open interval `[result[i], result[i + 1])`. The limits on count and width bound the total at 6400.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <array>
#include <cstddef>

template<std::size_t... Widths>
constexpr auto offsets() {
    constexpr std::size_t n = sizeof...(Widths);
    static_assert(n <= 32 && ((Widths <= 200) && ...), "report limits");
    std::array<std::size_t, n> widths{Widths...};
    std::array<std::size_t, n + 1> result{};
    for (std::size_t i = 0; i < n; ++i)
        result[i + 1] = result[i] + widths[i];
    return result;
}

bool run_case() {
    constexpr auto at = offsets<3, 0, 2, 4>();
    static_assert(at[0] == 0 && at[1] == 3 && at[2] == 3);
    static_assert(at[3] == 5 && at[4] == 9);
    constexpr auto none = offsets<>();
    static_assert(none.size() == 1 && none[0] == 0);
    std::array<char, at.back()> row{};
    return row.size() == 9 && offsets<200>().back() == 200;
}

int main() { return !run_case(); }
```

**Trace the result**

Widths 3, 0, 2 and 4 yield boundaries 0, 3, 3, 5 and 9. Adjacent equal boundaries represent an empty column. Even an empty schema retains the starting zero. Using the final value as an array bound requires a compile-time result.

## II. Real-world case - MSVC STL `<__msvc_iter_core.hpp>`

[__msvc_iter_core.hpp · L513-L522](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/__msvc_iter_core.hpp#L513-L522) (abridged, with internal macros and names from the repository snapshot).

```cpp
constexpr size_t _Meta_find_index_i_(const bool* const _Ptr, const size_t _Count, size_t _Idx = 0) {
    // return the index of the first true in the _Count bools at _Ptr, or _Meta_npos if all are false
    for (; _Idx < _Count; ++_Idx) {
        if (_Ptr[_Idx]) {
            return _Idx;
        }
    }

    return _Meta_npos;
}
```

The library helper also loops over an array, searching for the first true element. Our loop keeps every intermediate sum. Neither algorithm needs a new template instantiation per index.

## III. Caveats

A `constexpr` function may still execute at runtime. The `constexpr` variable initializers and array template argument here require constant expressions. Try reducing the result length to `n` and inspect the final write.

## IV. Practice

- 0 - [Reserve one slot for the origin and one per endpoint, then accumulate the widths.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/16-compile-time-computation/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/16-compile-time-computation/0.cpp`

```bash
d2x checker templates-16-compile-time-computation-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review [C++14 constexpr loops](../cpp14/06-relaxed-constexpr.md) and [C++17 folds](../cpp17/05-fold-expressions.md). Next we use the total width in a report.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
