<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/01-template-deduction.html
[English]: ./01-template-deduction.html

# Deducing Array Types and Bounds

A sampler hands us a built-in array. Can one argument locate its last element and preserve write access? Array reference deduction goes back to C++98. We use C++11 `decltype` to check the result.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/template_argument_deduction) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/01-template-deduction.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/01-template-deduction/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A function parameter written as `T samples[N]` adjusts to a pointer, losing the bound. A reference binds directly to the array and exposes `N` to deduction.

## I. Basic usage and scenarios

Read `T (&samples)[N]` from the name outwards. The parentheses bind `samples` to `&` first. It refers to an array of `N` elements of type `T`. Returning `T&` gives access to the original element.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <type_traits>

template<class T, std::size_t N>
T& last_sample(T (&samples)[N]) {
    return samples[N - 1];
}

bool run_case() {
    int row[] = {4, 7, 9};
    const short one[] = {8};
    static_assert(std::is_same<decltype(last_sample(one)), const short&>::value,
                  "preserve read-only access");
    last_sample(row) = 5;
    return row[0] == 4 && row[2] == 5 && last_sample(one) == 8
        && last_sample("abc") == '\0';
}

int main() { return !run_case(); }
```

**Trace the result**

For `row`, the compiler deduces `int` and 3. Assignment changes index 2. For `one` it deduces `const short` and 1, giving read-only access. The literal `"abc"` has four elements including its terminator.

## II. Real-world case - MSVC STL `<xutility>`

[xutility · L2301-L2304](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L2301-L2304) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty, size_t _Size>
_NODISCARD constexpr size_t size(const _Ty (&)[_Size]) noexcept {
    return _Size;
}
```

The array overload of `std::size` uses the same parentheses and returns the deduced `_Size`. It only inspects the bound, so a read-only reference suffices.

## III. Caveats

Standard built-in arrays have positive bounds. A pointer carries no deducible bound and cannot be passed here. Remove `&` from the return type and compare the diagnostics for the assignment and the assertion.

## IV. Practice

- 0 - [Preserve the bound with an array reference and return the last element using zero-based indexing.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/01-template-deduction/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/01-template-deduction/0.cpp`

```bash
d2x checker templates-01-template-deduction-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare the [three deduction patterns](../cpp11/24-template-type-deduction.md). C++17 added `std::size` for a uniform way to query arrays and containers.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
