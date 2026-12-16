<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/05-type-traits.html
[English]: ./05-type-traits.html

# Type Traits and Normalization

A report key should ignore references and top-level cv qualifiers while preserving array bounds. C++11 standardized common traits. C++14 `_t` aliases make transformations easy to compose.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/remove_cvref) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/05-type-traits.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/05-type-traits/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

`const int&` and `int` represent the same kind of numeric source. An `int[3]` has a different shape from an `int*`. Decide which distinctions matter before choosing a transformation.

## I. Basic usage and scenarios

The inner `remove_reference_t` obtains the referred-to type. The outer `remove_cv_t` strips its top-level `const` and `volatile`. A transformation produces a type, while a predicate such as `is_arithmetic` exposes a Boolean `value`.

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <type_traits>

template<class T>
using Key = std::remove_cv_t<std::remove_reference_t<T>>;

template<class T>
struct NumericKey : std::is_arithmetic<Key<T>> {};

bool run_case() {
    using Row = const int (&)[3];
    static_assert(std::is_same<Key<Row>, int[3]>::value, "keep extent");
    static_assert(std::is_same<Key<const int* const&>, const int*>::value,
                  "preserve pointee qualifiers");
    static_assert(!std::is_same<Key<Row>, std::decay_t<Row>>::value, "array vs pointer");
    return NumericKey<const long&>::value && NumericKey<volatile double&&>::value
        && !NumericKey<Row>::value && !NumericKey<int*>::value;
}

int main() { return !run_case(); }
```

**Trace the result**

`Row` becomes `const int[3]` and then `int[3]`. The pointer case loses only the pointer's own const qualification. Its pointee stays const. Both numeric reference cases pass the arithmetic test.

## II. Real-world case - MSVC STL `<xtr1common>`

[xtr1common · L241-L246](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L241-L246) (abridged, with internal macros and names from the repository snapshot).

```cpp
template <class _Ty>
using _Remove_cvref_t _MSVC_KNOWN_SEMANTICS = remove_cv_t<remove_reference_t<_Ty>>;

#if _HAS_CXX20
_EXPORT_STD template <class _Ty>
using remove_cvref_t = _Remove_cvref_t<_Ty>;
```

The snapshot nests the same aliases in `_Remove_cvref_t` and exposes the result under its C++20 public name.

## III. Caveats

Reverse the two operations and `remove_cv_t` sees a reference, leaving the referred-to qualifiers intact. Replace them with `decay_t` and an array becomes a pointer. Each change passes some tests. Which assertion fails first?

## IV. Practice

- 0 - [Normalize the type in the right order and apply the arithmetic predicate to the result.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/05-type-traits/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/05-type-traits/0.cpp`

```bash
d2x checker templates-05-type-traits-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++20 added `std::remove_cvref_t`. Revisit [array deduction](./01-template-deduction.md) to see when passing by value has already discarded a bound.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
