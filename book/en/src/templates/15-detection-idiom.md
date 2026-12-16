<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/15-detection-idiom.html
[English]: ./15-detection-idiom.html

# Detecting a Callable Contract

A filter must work through a const object, return exactly `bool` and guarantee a nonthrowing call. C++17 `std::void_t` and `if constexpr` let us verify these conditions in stages.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/void_t) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/15-detection-idiom.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/15-detection-idiom/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A scoring function also accepts integers. A function that happens never to throw may lack a `noexcept` guarantee. Both distinctions belong in the tests.

## I. Basic usage and scenarios

First form the call result with `decltype`. Only a valid expression lets `void_t` match the partial specialization. Next check the result type and exception specification there. Finally `if constexpr` routes unsuitable inputs to the rejection branch.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <type_traits>
#include <utility>

template<class T>
using Result = decltype(std::declval<const T&>()(std::declval<int&>()));

template<class T, class = void>
struct SafeFilter : std::false_type {};

template<class T>
struct SafeFilter<T, std::void_t<Result<T>>>
    : std::bool_constant<std::is_same_v<Result<T>, bool>
                      && noexcept(std::declval<const T&>()(std::declval<int&>()))> {};

struct Positive { bool operator()(int n) const noexcept { return n > 0; } };
struct Mutable { bool operator()(int) noexcept { return true; } };
struct Rvalues { bool operator()(int&&) const noexcept { return true; } };
struct Risky { bool operator()(int) const { return false; } };
struct Score { int operator()(int n) const noexcept { return n; } };

template<class T>
bool accepts(const T& filter, int value) noexcept {
    if constexpr (SafeFilter<T>::value) return filter(value);
    else return false;
}

bool run_case() {
    static_assert(SafeFilter<Positive>::value);
    static_assert(!SafeFilter<Mutable>::value && !SafeFilter<int>::value);
    static_assert(!SafeFilter<Rvalues>::value);
    static_assert(!SafeFilter<Risky>::value && !SafeFilter<Score>::value);
    return accepts(Positive{}, 5) && !accepts(Positive{}, -1)
        && !accepts(Score{}, 2) && !accepts(0, 2);
}

int main() { return !run_case(); }
```

**Trace the result**

`Mutable` cannot be called through a const object and stays in the primary template alongside `int`. `Risky` and `Score` reach the specialization but fail the exception and return-type checks respectively. Only `Positive` executes.

## II. Real-world case - MSVC STL `<xutility>`

[xutility · L1567-L1571](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L1567-L1571) (abridged, with internal macros and names from the repository snapshot).

```cpp
template <class _Iter, class = void>
constexpr bool _Has_nothrow_unwrapped = false;
template <class _Iter>
constexpr bool _Has_nothrow_unwrapped<_Iter, void_t<decltype(_STD declval<_Iter>()._Unwrapped())>> =
    noexcept(_STD declval<_Iter>()._Unwrapped());
```

`_Has_nothrow_unwrapped` also uses `void_t` to establish validity before evaluating `noexcept`. Moving the second step into an unguarded primary template would break types missing the member.

## III. Caveats

Match the argument category to the actual call. Here `std::declval<int&>()` models the named parameter `value`. It prevents the probe from accepting a filter that handles only rvalues.

## IV. Practice

- 0 - [Probe a const filter with an integer lvalue, then check the return type and exception specification.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/15-detection-idiom/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/15-detection-idiom/0.cpp`

```bash
d2x checker templates-15-detection-idiom-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare [detecting a size member](../cpp17/14-detection.md). C++20 compound requirements can express the operation, exception constraint and return constraint together.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
