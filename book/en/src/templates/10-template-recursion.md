<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/10-template-recursion.html
[English]: ./10-template-recursion.html

# Recursive Templates for Array Shapes

Count the scalar elements in a multidimensional array and recover their type. C++98 partial specialization supports recursive decomposition. We store the count with C++11 `constexpr`.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/remove_all_extents) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/10-template-recursion.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/10-template-recursion/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

`sizeof` measures bytes. One instantiation can give us both an element count and the innermost type.

## I. Basic usage and scenarios

Define the base case first. An ordinary element occupies one cell and retains its type. For `T[N]`, peel off the outer dimension, delegate to `Shape<T>` and multiply by that dimension's length.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <type_traits>

template<class T>
struct Shape {
    using scalar = T;
    static constexpr std::size_t cells = 1;
};

template<class T, std::size_t N>
struct Shape<T[N]> {
    using scalar = typename Shape<T>::scalar;
    static constexpr std::size_t cells = N * Shape<T>::cells;
};

bool run_case() {
    using Grid = const short[2][3][4];
    static_assert(std::is_same<Shape<Grid>::scalar, const short>::value, "keep const");
    static_assert(Shape<Grid>::cells == 24, "multiply all dimensions");
    return Shape<int>::cells == 1 && Shape<int[5]>::cells == 5
        && Shape<int*[2]>::cells == 2;
}

int main() { return !run_case(); }
```

**Trace the result**

`Grid` sheds 2, 3 and 4, leaving `const short`. Working back gives 1, 4, 12 and 24. A pointer has no array bound, so `int*[2]` loses just one dimension.

## II. Real-world case - MSVC STL `<type_traits>`

[type_traits · L162-L170](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits#L162-L170) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS remove_all_extents { // remove all array extents
    using type = _Ty;
};

template <class _Ty, size_t _Ix>
struct remove_all_extents<_Ty[_Ix]> {
    using type = typename remove_all_extents<_Ty>::type;
};
```

`remove_all_extents` likewise feeds the inner `_Ty` back into the template until the primary template supplies the original element type. Only a type result is needed there.

## III. Caveats

Every step must shrink the problem. Recursing on `T[N]` again would depend on an unfinished instantiation. Our example handles known bounds only. Unknown bounds need a separate rule.

## IV. Practice

- 0 - [Obtain the scalar type from the inner Shape and multiply the cell count by this dimension.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/10-template-recursion/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/10-template-recursion/0.cpp`

```bash
d2x checker templates-10-template-recursion-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review [partial specialization](./02-specialization.md). For purely numeric iteration consider a [constant-evaluated loop](./16-compile-time-computation.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
