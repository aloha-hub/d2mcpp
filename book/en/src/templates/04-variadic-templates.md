<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/04-variadic-templates.html
[English]: ./04-variadic-templates.html

# Variadic Templates

One report row can draw from a string, a vector and an array. C++11 parameter packs let a single call collect the column lengths in order.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/parameter_pack) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/04-variadic-templates.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/04-variadic-templates/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

The input types can differ while the result has a uniform element type. Only the number of arguments determines how many slots the output array needs.

## I. Basic usage and scenarios

`Sources` is a type pack and `sources` is a function parameter pack. `sizeof...(Sources)` counts the types. An ellipsis after the entire call expression expands that call once per argument.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <string>
#include <vector>

template<class... Sources>
std::array<std::size_t, sizeof...(Sources)>
lengths(const Sources&... sources) {
    return {{sources.size()...}};
}

bool run_case() {
    std::string word = "sun";
    std::vector<int> ids{9, 4};
    std::array<int, 0> none{};
    auto sizes = lengths(word, ids, none);
    return sizes.size() == 3 && sizes[0] == 3 && sizes[1] == 2 && sizes[2] == 0
        && lengths().empty() && lengths(ids)[0] == 2;
}

int main() { return !run_case(); }
```

**Trace the result**

Three arguments produce `word.size(), ids.size(), none.size()`, yielding 3, 2 and 0. With no arguments the expansion is empty. Passing one empty source would instead produce a one-element array.

## II. Real-world case - MSVC STL `<tuple>`

[tuple · L1172-L1176](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/tuple#L1172-L1176) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class... _Types>
_NODISCARD constexpr tuple<_Unrefwrap_t<_Types>...> make_tuple(_Types&&... _Args) { // make tuple from elements
    using _Ttype = tuple<_Unrefwrap_t<_Types>...>;
    return _Ttype(_STD forward<_Types>(_Args)...);
}
```

`make_tuple` transforms each type in the return type, then expands matching types and arguments together during construction. Read the first expansion before following the two packs through `forward`.

## III. Caveats

Each source needs a `size()` callable on a const lvalue with a result suitable for list-initializing `std::size_t`. Try a string literal and locate the failure. Built-in arrays have no such member.

## IV. Practice

- 0 - [Use the pack length in the return type and expand the size calls in the initializer list.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/04-variadic-templates/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/04-variadic-templates/0.cpp`

```bash
d2x checker templates-04-variadic-templates-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

A C++17 [fold expression](../cpp17/05-fold-expressions.md) can reduce a pack to one result. Here we retain all the individual lengths.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
