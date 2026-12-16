<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp11/44-inspect-types.html
[English]: ./44-inspect-types.html

# Inspecting types with decltype and is_same

C++11 introduced decltype and is_same. Use them to explain why two sevens in the debugger permit different operations. See Effective Modern C++ Items 1-4 and 28.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/is_same) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp11/44-inspect-types.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/44-inspect-types/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

typeid discards top-level cv and reference distinctions. Its name format varies. For an exploratory diagnostic, declare an incomplete Show<T> and instantiate Show<decltype(alias)> locally. Remove the deliberate error and record the result with static_assert.

## I. Basic usage and scenarios

Predict T, the parameter declaration, and the value category of its name separately. An extra pair of parentheses selects expression rules.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <type_traits>

template<class T>
bool inspect(T&& x) {
    using Param = decltype(x);
    using Expr = decltype((x));
    return std::is_same<Param, T&&>::value
        && std::is_same<Expr, T&>::value;
}

bool run_case() {
    const int n = 7;
    auto copy = n;
    auto& alias = n;
    static_assert(std::is_same<decltype(copy), int>::value, "copy");
    static_assert(std::is_same<decltype(alias), const int&>::value, "alias");
    return inspect(n) && inspect(7);
}

int main() { return !run_case(); }
```

**Trace the result**

With n, T is const int& and both types collapse to const int&. With 7, T is int and the two results are int&& and int&. Checking only lvalues would miss an error.

## II. Real-world case - MSVC STL `<xtr1common>`

[xtr1common · L77-L78](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L77-L78) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty1, class _Ty2>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS is_same : bool_constant<__is_same(_Ty1, _Ty2)> {};
```

This Clang branch uses an intrinsic. The public value tests identity, even when conversion would succeed.

## III. Caveats

Try const int a[3]{}. A value copy with auto produces a pointer. An auto& binding preserves the array bound.

## IV. Practice

- 0 - [Supply the declared parameter, named expression and copy types.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/44-inspect-types/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp11/tests/44-inspect-types/0.cpp`

```bash
d2x checker cpp11-44-inspect-types-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 adds is_same_v. See [perfect forwarding](./20-perfect-forwarding.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
