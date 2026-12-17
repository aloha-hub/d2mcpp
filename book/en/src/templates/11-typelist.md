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

## Advanced lab · Find the first matching column

A row contains two `Value` columns. A correction must affect only the first. A type list records column names and a `std::array` holds the text. The compiler computes the index from types, leaving a single element access at runtime. The bound `sizeof...(Fields)` ties the row length to the schema.

Every recursive step returns an index relative to **its own list**, using that list's length for a miss. The empty list can only miss, so its result is zero. A hit at the head also returns zero. The current length distinguishes the two cases.

| Key | Stopping point | Result on the way back |
| --- | --- | --- |
| `Sensor` | Match at the head | `0` |
| `Value` | Match after skipping `Sensor` | `1 + 0` |
| `Unit` | Empty list after four skips | `1 + 1 + 1 + 1 + 0` |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <string>
#include <type_traits>

template<class... Ts> struct Schema {};

template<class Key, class List> struct First;

template<class Key>
struct First<Key, Schema<>> : std::integral_constant<std::size_t, 0> {};

template<class Key, class... Tail>
struct First<Key, Schema<Key, Tail...>>
    : std::integral_constant<std::size_t, 0> {};

template<class Key, class Head, class... Tail>
struct First<Key, Schema<Head, Tail...>>
    : std::integral_constant<std::size_t, 1 + First<Key, Schema<Tail...>>::value> {};

template<class Key, class... Fields>
std::string* lookup(Schema<Fields...>, std::array<std::string, sizeof...(Fields)>& row) {
    constexpr auto i = First<Key, Schema<Fields...>>::value;
    return i < row.size() ? &row[i] : nullptr;
}

struct Sensor;
struct Time;
struct Value;
struct Unit;

bool run_case() {
    using Row = Schema<Sensor, Value, Value, Time>;
    static_assert(First<Sensor, Row>::value == 0, "head");
    static_assert(First<Value, Row>::value == 1, "first occurrence");
    static_assert(First<Time, Row>::value == 3, "last");
    static_assert(First<Unit, Row>::value == 4, "one past the end");
    static_assert(First<Unit, Schema<>>::value == 0, "empty schema");
    std::array<std::string, 4> row{{"A", "5", "6", "noon"}};
    std::array<std::string, 0> empty{};
    auto cell = lookup<Value>(Row{}, row);
    if (cell != &row[1]) return false;
    *cell = "8";
    return row[1] == "8" && row[2] == "6" && !lookup<Unit>(Row{}, row)
        && !lookup<Sensor>(Schema<>{}, empty);
}

int main() { return !run_case(); }
```

**Why repeat `Key`?** The pattern `First<Key, Schema<Key, Tail...>>` requires the target and first column to have the same type. It is more specialized than the rule for an arbitrary `Head`. A match stops further instantiation of the tail search.

Using unsigned `-1` for the empty result makes the next addition wrap to zero. A missing column could then select the final cell. Start with the two `Unit` assertions. Check `i < row.size()` before forming an element reference. A successful pointer remains usable only while its row lives.

## IV. Practice

- 0 - [Compute the list length and join the packs while preserving order and duplicates.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/11-typelist/0.cpp)
- 1 - [Compute the first match recursively, use the column count for absence and check the index before taking an address.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/11-typelist/1.cpp)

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
