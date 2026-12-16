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

## IV. Practice

- 0 - [Expand the tail pack, forward the tuple and factory arguments and preserve member references.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/02-tuple/0.cpp)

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
