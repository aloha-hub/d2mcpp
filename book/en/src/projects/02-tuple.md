<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/02-tuple.html
[English]: ./02-tuple.html

# Build a tuple with indexed access and reference preservation

C++11 variadic templates can store a heterogeneous record. Use C++17 `if constexpr` for indexed access and `decltype(auto)` to preserve references and constness.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/tuple) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/02-tuple.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/02-tuple/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

One row contains two integers and an exclusive resource. An integer type alone cannot identify a column. An index can. Updating column zero must change the row and extracting the last column must transfer ownership.

## I. Basic usage and scenarios

**Expand the layout.** `Tuple<int, int, P>` holds one `int` and a `Tuple<int, P>`. The chain ends with `Tuple<>`. The `pack` factory stores decayed values. Each constructor takes values so you can trace which layer receives each argument.

**Descend through the layers.** For `at<2>`, follow `tail` twice and select `head`. Forward the current tuple each time. At zero the compiler discards the recursive branch. Predict which assertion fails if you remove the parentheses around the returned member expression.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

template<class... T> struct Tuple;

template<> struct Tuple<> {
    static constexpr std::size_t size = 0;
};

template<class Head, class... Tail>
struct Tuple<Head, Tail...> {
    static constexpr std::size_t size = 1 + sizeof...(Tail);
    Head head;
    Tuple<Tail...> tail;

    explicit Tuple(Head first, Tail... rest)
        : head(std::move(first)), tail(std::move(rest)...) {}
};

template<std::size_t I, class T>
decltype(auto) at(T&& t) {
    static_assert(I < std::decay_t<T>::size, "index out of bounds");
    if constexpr (I == 0)
        return (std::forward<T>(t).head);
    else
        return at<I - 1>(std::forward<T>(t).tail);
}

template<class... A>
auto pack(A&&... a) {
    return Tuple<std::decay_t<A>...>(std::forward<A>(a)...);
}

bool run_case() {
    auto empty = pack();
    static_assert(decltype(empty)::size == 0);
    int n = 5;
    auto row = pack(n, 6, std::make_unique<int>(7));
    const auto& view = row;
    static_assert(decltype(row)::size == 3);
    static_assert(std::is_same_v<decltype(at<1>(row)), int&>);
    static_assert(std::is_same_v<decltype(at<1>(view)), const int&>);
    static_assert(std::is_same_v<decltype(at<1>(std::move(row))), int&&>);
    static_assert(std::is_same_v<decltype(at<1>(std::move(view))), const int&&>);
    at<0>(row) = 10;
    auto owner = at<2>(std::move(row));
    return n == 5 && at<0>(view) == 10 && at<1>(row) == 6
        && owner && *owner == 7 && !at<2>(row);
}

int main() { return !run_case(); }
```

**Trace the result**

An unparenthesized member access gives `decltype` the member's declared type. Parentheses make the expression's value category count. Four assertions exercise mutable and const lvalues and rvalues. Writing column zero leaves `n` alone. Moving the last column empties only the row's pointer.

## II. Real-world case - MSVC STL `<tuple>`

[tuple · L1079-L1089](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/tuple#L1079-L1089) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <size_t _Index, class... _Types>
_NODISCARD constexpr tuple_element_t<_Index, tuple<_Types...>>& get(tuple<_Types...>& _Tuple) noexcept {
    using _Ttype = typename tuple_element<_Index, tuple<_Types...>>::_Ttype;
    return static_cast<_Ttype&>(_Tuple)._Myfirst._Val;
}

_EXPORT_STD template <size_t _Index, class... _Types>
_NODISCARD constexpr const tuple_element_t<_Index, tuple<_Types...>>& get(const tuple<_Types...>& _Tuple) noexcept {
    using _Ttype = typename tuple_element<_Index, tuple<_Types...>>::_Ttype;
    return static_cast<const _Ttype&>(_Tuple)._Myfirst._Val;
}
```

MSVC STL uses `tuple_element` to locate the layer and overloads to distinguish const and mutable lvalues. The recursive version preserves that distinction by forwarding at every step.

## III. Caveats

Indices must be compile-time constants. A reference into a temporary tuple can dangle. Repeated by-value moves of the tail can take quadratic work. `decay_t` converts arrays to pointers, so the tuple does not extend their lifetime.

## Advanced lab · When is lookup by type unambiguous?

In `Tuple<int, int, P>` the pointer has a unique type. For `int` the first match gives no evidence that the caller meant the first column. Offer lookup by type only when there is exactly one match. Index lookup remains available for repeated types.

### Separate declared types from expression types

1. Keep the `head/tail` layout in a simple aggregate. Compare each declared element type with `is_same` and sum the results. The initial zero makes the fold valid even for an empty tuple. A duplicate gives 2 and a missing type gives 0.
2. `decay_t<Row>` removes the outer reference and const qualification for `Matches`. Element types still require exact equality. Unparenthesized `decltype(row.head)` reads the member's declared type.
3. Parenthesize the returned member so `decltype(auto)` deduces a reference from the expression. Forward at every level because the named parameter `row` is an lvalue inside the function.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

template<class... T> struct Tuple;
template<> struct Tuple<> {};
template<class H, class... T> struct Tuple<H, T...> {
    H head;
    Tuple<T...> tail;
};

template<class Key, class Row> struct Matches;
template<class Key, class... T>
struct Matches<Key, Tuple<T...>> {
    static constexpr std::size_t count =
        (std::size_t{0} + ... + std::is_same_v<Key, T>);
};

template<class Key, class Row,
         std::enable_if_t<Matches<Key, std::decay_t<Row>>::count == 1, int> = 0>
decltype(auto) column(Row&& row) {
    if constexpr (std::is_same_v<Key, decltype(row.head)>)
        return (std::forward<Row>(row).head);
    else
        return column<Key>(std::forward<Row>(row).tail);
}

// Detect whether overload resolution can form column<Key>(row).
template<class Key, class Row, class = void>
struct HasColumn : std::false_type {};
template<class Key, class Row>
struct HasColumn<Key, Row, std::void_t<decltype(column<Key>(std::declval<Row>()))>>
    : std::true_type {};

bool run_case() {
    using P = std::unique_ptr<int>;
    using Row = Tuple<int, int, P>;
    static_assert(!HasColumn<int, Tuple<>&>::value);
    static_assert(!HasColumn<int, Row&>::value);
    static_assert(!HasColumn<long, Row&>::value);
    static_assert(HasColumn<P, Row&>::value);
    Row row{1, {2, {std::make_unique<int>(3), {}}}};
    const auto& view = row;
    static_assert(std::is_same_v<decltype(column<P>(view)), const P&>);
    static_assert(std::is_same_v<decltype(column<P>(std::move(row))), P&&>);
    auto& slot = column<P>(row);
    if (!slot) return false;
    *slot = 9;
    auto owner = column<P>(std::move(row));
    return owner && *owner == 9 && !slot && row.head == 1 && row.tail.head == 2;
}

int main() { return !run_case(); }
```

**How can a passing test check an invalid call?** `HasColumn` places the call in the substitution context of `void_t`. A failed constraint leaves no viable overload, discarding the specialization and selecting the primary template with value `false`. A `static_assert` inside the function body could cause a hard error during return type deduction instead.

Putting `std::move(row)` in `decltype` moves nothing. The final initialization transfers the pointer to `owner` by move construction. The earlier reference `slot` still names the original third column, now empty. This named tuple stays alive throughout the test. A reference to a member of a temporary tuple could dangle by the next statement.

## IV. Practice

- 0 - [Expand the tail pack, forward the tuple and factory arguments and preserve member references.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/02-tuple/0.cpp)
- 1 - [Count exact matches, constrain the overload and preserve references through recursion.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/02-tuple/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/02-tuple/0.cpp`

```bash
d2x checker projects-02-tuple-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review [variadic templates](../cpp11/15-variadic-templates.md) and [if constexpr](../cpp17/01-if-constexpr.md). Use `index_sequence` to write an `apply` that handles an empty tuple too.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
