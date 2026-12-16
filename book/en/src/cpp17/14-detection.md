<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp17/14-detection.html
[English]: ./14-detection.html

# Expression detection with void_t and if constexpr

C++17 standardizes void_t. A batch interface can count containers and treat a scalar as one item.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/void_t) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/14-detection.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/14-detection/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Match the exact expression including constness and reference category. See Item 27 on limiting template candidates.

## I. Basic usage and scenarios

The primary defaults to void. A valid expression maps to void and selects the specialization. Immediate substitution failure leaves the primary. declval constructs nothing.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <type_traits>
#include <utility>
#include <vector>
#include <cstddef>

template<class T, class = void>
struct has_size : std::false_type {};

template<class T>
struct has_size<T, std::void_t<decltype(std::declval<const T&>().size())>>
    : std::true_type {};

struct Mutable { int size() { return 8; } };
struct LvalueOnly {
    std::size_t size() const & { return 4; }
    std::size_t size() const && = delete;
};
struct RvalueOnly {
    std::size_t size() const && { return 7; }
};

template<class T>
std::size_t count(const T& x) {
    if constexpr (has_size<T>::value) return x.size();
    else return 1;
}

bool run_case() {
    static_assert(!has_size<Mutable>::value, "requires const access");
    static_assert(has_size<LvalueOnly>::value, "detect size on const T&");
    static_assert(!has_size<RvalueOnly>::value, "reject rvalue-only size");
    if (count(LvalueOnly{}) != 4 || count(RvalueOnly{}) != 1) return false;
    return count(7) == 1 && count(Mutable{}) == 1
        && count(std::vector<int>{}) == 0
        && count(std::vector<int>{2, 4}) == 2;
}

int main() { return !run_case(); }
```

**Check**　Even for a temporary argument, the named parameter is a const lvalue. Opposite reference qualifiers distinguish an lvalue probe from an rvalue probe.

**Trace the result**

Mutable has a size member inaccessible to a const lvalue. An empty vector has a size of zero. Ordinary if would still type-check the invalid scalar call.

## II. Real-world case - MSVC STL `<type_traits>`

[type_traits · L108-L112](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits#L108-L112) (abridged, with internal macros and names from the repository snapshot).

```cpp
template <class _Ty>
struct _Add_reference<_Ty, void_t<_Ty&>> { // (referenceable type)
    using _Lvalue = _Ty&;
    using _Rvalue = _Ty&&;
};
```

The library checks whether a reference to the candidate type can be formed. void falls back to the primary.

## III. Caveats

A void-returning size still passes the expression test. Check convertibility to size_t as a separate requirement and decide how to handle negative sizes.

## IV. Practice

- 0 - [Match the actual const argument and choose the compile-time branch.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/14-detection/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp17/tests/14-detection/0.cpp`

```bash
d2x checker cpp17-14-detection-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare [C++11 SFINAE](../cpp11/21-sfinae.md) and C++20 requires expressions.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
