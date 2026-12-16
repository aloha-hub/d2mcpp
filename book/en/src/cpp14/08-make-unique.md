<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp14/08-make-unique.html
[English]: ./08-make-unique.html

# Factories and initialization with make_unique

C++14 adds make_unique. A factory conversion can change which constructor runs. See Items 7, 18 and 21.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/memory/unique_ptr/make_unique) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/08-make-unique.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/08-make-unique/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Three identical samples and two distinct readings have different sizes. Both overloads compile.

## I. Basic usage and scenarios

Forwarding uses parentheses. Give a braced list an explicit Row type first. The array overload takes a runtime size.

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <memory>
#include <vector>
#include <utility>

bool run_case() {
    using Row = std::vector<int>;
    auto repeated = std::make_unique<Row>(3, 8);
    auto listed = std::make_unique<Row>(Row{3, 8});
    auto scratch = std::make_unique<int[]>(3);
    auto owner = std::move(repeated);
    return !repeated && *owner == Row{8, 8, 8}
        && *listed == Row{3, 8} && scratch[0] == 0 && scratch[2] == 0;
}

int main() { return !run_case(); }
```

**Trace the result**

Expect three eights, a pair of readings and zero-initialized integers. Ownership transfers to owner. A non-null check alone would miss a shape error.

## II. Real-world case - MSVC STL `<memory>`

[memory · L3671-L3673](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L3671-L3673) (abridged, with internal macros and names from the repository snapshot).

```cpp
_NODISCARD_SMART_PTR_ALLOC _CONSTEXPR23 unique_ptr<_Ty> make_unique(_Types&&... _Args) { // make a unique_ptr
    return unique_ptr<_Ty>(new _Ty(_STD forward<_Types>(_Args)...));
}
```

The parentheses in new and pack expansion through forward explain the fill constructor.

## III. Caveats

Known-bound arrays are disabled. Use unique_ptr with a deleter for custom cleanup. C++17 changed argument evaluation interleaving, so revisit older exception examples in that context.

## IV. Practice

- 0 - [Build a repeated row, an explicit list and a runtime-sized array.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/08-make-unique/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp14/tests/08-make-unique/0.cpp`

```bash
d2x checker cpp14-08-make-unique-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++11 provides [unique_ptr](../cpp11/27-smart-pointers.md). Write scalar elements before reading them with C++20 make_unique_for_overwrite.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
