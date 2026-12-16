<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/07-enable-if.html
[English]: ./07-enable-if.html

# Constraining Constructors with enable_if

A sequence number accepts unsigned integers and excludes flags. Constructors have no return type, so we place C++11 `enable_if` in the template parameter list using the C++14 `enable_if_t` shorthand.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/enable_if) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/07-enable-if.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/07-enable-if/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

An ordinary `unsigned` parameter allows negative arguments to undergo implicit conversion. Deducing the source type first lets the constructor reject such inputs at the call site.

## I. Basic usage and scenarios

When the condition holds, `enable_if_t<condition, int>` supplies the type of an unnamed non-type template parameter. Its default argument is zero. When the condition fails, the missing type removes the constructor template from consideration.

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <type_traits>

struct Sequence {
    unsigned long long value;

    template<class T, std::enable_if_t<
        std::is_unsigned<T>::value && std::is_integral<T>::value
        && !std::is_same<T, bool>::value, int> = 0>
    explicit Sequence(T n) : value(n) {}
};

bool run_case() {
    static_assert(std::is_constructible<Sequence, unsigned>::value, "accept unsigned");
    static_assert(!std::is_constructible<Sequence, int>::value, "reject signed");
    static_assert(!std::is_constructible<Sequence, bool>::value, "reject flags");
    static_assert(!std::is_constructible<Sequence, double>::value, "reject floats");
    Sequence first(0u), next(static_cast<unsigned short>(17));
    return first.value == 0 && next.value == 17;
}

int main() { return !run_case(); }
```

**Trace the result**

`0u` and `unsigned short` qualify. Both the integral and unsigned predicates hold for `bool`, requiring a separate exclusion. `is_constructible` lets us test calls that would otherwise stop compilation.

## II. Real-world case - MSVC STL `<xtr1common>`

[xtr1common · L49-L58](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L49-L58) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <bool _Test, class _Ty = void>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS enable_if {}; // no member "type" when !_Test

template <class _Ty>
struct enable_if<true, _Ty> { // type is _Ty for _Test
    using type = _Ty;
};

_EXPORT_STD template <bool _Test, class _Ty = void>
using enable_if_t = typename enable_if<_Test, _Ty>::type;
```

The primary template has no `type`. Only the partial specialization for `true` provides it. The final alias accesses exactly that member.

## III. Caveats

`explicit` controls implicit conversions. It cannot by itself prevent direct initialization such as `Sequence(-1)`. Our type filter rejects even positive `int` values. Enforce any value range separately.

## IV. Practice

- 0 - [Combine the integral and unsigned predicates, exclude bool and inspect both positive and negative construction tests.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/07-enable-if/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/07-enable-if/0.cpp`

```bash
d2x checker templates-07-enable-if-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++20 can express the same constraints with `requires`. Revisit [expression SFINAE](./06-sfinae.md) to trace why a candidate disappears.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
