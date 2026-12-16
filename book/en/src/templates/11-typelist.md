<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/11-typelist.html
[English]: ./11-typelist.html

# Type Lists and Concatenation

Define header and payload columns separately, then assemble a report row at compile time. C++11 variadic templates can hold an arbitrary sequence of types in a type list.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/parameter_pack) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/11-typelist.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/11-typelist/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Column order requires only type names. We never construct column values and can even leave `Id`, `Time` and `Value` incomplete.

## I. Basic usage and scenarios

`Types` wraps a pack in a single type. A partial specialization of `Concat` matches two lists, deduces `A...` and `B...` separately and expands both into one argument list.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <type_traits>

template<class... Fields>
struct Types {
    static constexpr std::size_t size = sizeof...(Fields);
};

template<class Left, class Right>
struct Concat;

template<class... A, class... B>
struct Concat<Types<A...>, Types<B...>> {
    using type = Types<A..., B...>;
};

struct Id;
struct Value;
struct Time;

bool run_case() {
    using Header = Types<Id, Time>;
    using Payload = Types<Value, Value>;
    using Row = Concat<Header, Payload>::type;
    static_assert(std::is_same<Row, Types<Id, Time, Value, Value>>::value, "keep order");
    static_assert(std::is_same<Concat<Types<>, Row>::type, Row>::value, "left identity");
    static_assert(std::is_same<Concat<Row, Types<>>::type, Row>::value, "right identity");
    return Row::size == 4 && Types<>::size == 0;
}

int main() { return !run_case(); }
```

**Trace the result**

The left pack contributes `Id, Time` and the right contributes two copies of `Value`. Order and duplicates survive. Replacing either list with an empty one reproduces the other type exactly.

## II. Real-world case - MSVC STL `<variant>`

[variant · L225-L228](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/variant#L225-L228) (abridged, with internal macros and names from the repository snapshot).

```cpp
template <template <class...> class _List, class... _Items1, class... _Items2>
struct _Meta_concat_<_List<_Items1...>, _List<_Items2...>> {
    using type = _List<_Items1..., _Items2...>;
};
```

The `_Meta_concat_` helper in `variant` also takes the list template itself as the parameter `_List`, generalizing the same operation to other list templates.

## III. Caveats

`Types<A..., Types<B...>>` treats the entire right list as a single column. Two pairs would produce just three columns. Testing type equality catches even mistakes that leave the count unchanged.

## IV. Practice

- 0 - [Compute the list length and join the packs while preserving order and duplicates.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/11-typelist/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/11-typelist/0.cpp`

```bash
d2x checker templates-11-typelist-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review [pack expansion](./04-variadic-templates.md). To store actual values, compare [tuple and apply](../cpp17/15-apply-invoke.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
