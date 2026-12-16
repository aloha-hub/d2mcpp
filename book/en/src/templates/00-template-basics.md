<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/00-template-basics.html
[English]: ./00-template-basics.html

# Template Basics

A batch of samples has an element type and a fixed count. C++98 already supported class templates, function templates and integer template arguments. C++11 gives us `std::array` for storage, including batches of length zero.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/templates) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/00-template-basics.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/00-template-basics/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A writable length field could disagree with the storage capacity. Encoding `N` in the type gives the storage and the algorithm a common bound. Could a function taking only `Batch<int, 3>` also accept `Batch<int, 0>`?

## I. Basic usage and scenarios

`class T` declares a type parameter and `std::size_t N` declares a compile-time value parameter. Supply both when defining an object. The compiler then deduces them from the parameter pattern of `count_zero`. Here a zero means a value that compares equal to `T{}`.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <type_traits>

template<class T, std::size_t N>
struct Batch {
    std::array<T, N> values;
};

template<class T, std::size_t N>
std::size_t count_zero(const Batch<T, N>& batch) {
    std::size_t count = 0;
    for (const auto& value : batch.values) {
        if (value == T{}) ++count;
    }
    return count;
}

bool run_case() {
    Batch<int, 3> a{{{0, 4, 0}}};
    Batch<char, 2> b{{{'0', '1'}}};
    Batch<int, 0> empty{};
    static_assert(!std::is_same<decltype(a), decltype(empty)>::value, "extent matters");
    return count_zero(a) == 2 && count_zero(b) == 0 && count_zero(empty) == 0;
}

int main() { return !run_case(); }
```

**Trace the result**

The first call instantiates `count_zero<int, 3>` and finds matches at indices 0 and 2. The digit character `'0'` differs from a zero-initialized `char`. The empty batch skips the loop, leaving the count at zero. The assertion shows that changing the extent alone changes the type.

## II. Real-world case - MSVC STL `<array>`

[array · L401-L408](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/array#L401-L408) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty, size_t _Size>
class array { // fixed size array of values
public:
    static_assert(is_object_v<_Ty>, "The C++ Standard forbids containers of non-object types "
                                    "because of [container.requirements].");

    using value_type      = _Ty;
    using size_type       = size_t;
```

`array` also takes a type and an element count. Its `value_type` alias exposes the selected element type to generic code.

## III. Caveats

This function needs a valid `T{}` and a comparison usable as a condition. A user-defined default value may have no numeric meaning. If callers define their own missing value, pass the target as another function argument.

## IV. Practice

- 0 - [Use T and N in both storage and the function parameter, then compare with a value-initialized element.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/00-template-basics/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/00-template-basics/0.cpp`

```bash
d2x checker templates-00-template-basics-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Revisit [function and class templates](../cpp11/19-template-basics.md). C++17 [class template argument deduction](../cpp17/04-ctad.md) allows class template arguments to be omitted when deduction succeeds.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
