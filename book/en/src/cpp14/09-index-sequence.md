<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp14/09-index-sequence.html
[English]: ./09-index-sequence.html

# Projecting tuples with index_sequence

C++14 integer sequences describe a projection of heterogeneous log columns at compile time.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/integer_sequence) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/09-index-sequence.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/09-index-sequence/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A loop index cannot be a get template argument. The result type can vary across columns.

## I. Basic usage and scenarios

Select 2 and 0 explicitly, then generate every position from the type pack. Expand the entire get expression.

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <tuple>
#include <utility>
#include <cstddef>

template<class Tuple, std::size_t... I>
auto select_fields(const Tuple& row, std::index_sequence<I...>) {
    return std::make_tuple(std::get<I>(row)...);
}

template<class... T>
auto copy_fields(const std::tuple<T...>& row) {
    return select_fields(row, std::index_sequence_for<T...>{});
}

bool run_case() {
    auto row = std::make_tuple(8, 'x', 13);
    auto keys = select_fields(row, std::index_sequence<2, 0>{});
    return keys == std::make_tuple(13, 8) && copy_fields(row) == row
        && copy_fields(std::tuple<>{}) == std::tuple<>{};
}

int main() { return !run_case(); }
```

**Trace the result**

The first call produces (13, 8). The complete sequence is 0, 1, 2. An empty sequence needs no recursive base case.

## II. Real-world case - MSVC STL `<utility>`

[utility · L57-L64](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/utility#L57-L64) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <size_t... _Vals>
using index_sequence = integer_sequence<size_t, _Vals...>;

_EXPORT_STD template <size_t _Size>
using make_index_sequence = make_integer_sequence<size_t, _Size>;

_EXPORT_STD template <class... _Types>
using index_sequence_for = make_index_sequence<sizeof...(_Types)>;
```

index_sequence fixes the integer type to size_t. index_sequence_for uses just the pack length.

## III. Caveats

Ordinary elements are copied. A reference_wrapper is unwrapped. Argument positions do not guarantee evaluation order, so avoid side effects in the projection.

## Advanced lab · Argument position and evaluation order

Append field values to a log before incrementing them. A function argument list does not imply left-to-right evaluation. C++14 can expand a pack inside a braced initializer.

**Expand on paper**　For indices 0, 1 and 2, the first zero is followed by three elements shaped like `(void operation, 0)`. Initializer clauses are sequenced left to right. Casting to void prevents an overloaded comma from changing the operation.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <tuple>
#include <utility>
#include <array>
#include <string>
#include <cstddef>

template<class Tuple, class F, std::size_t... I>
void visit(Tuple& t, F& fn, std::index_sequence<I...>) {
    int ordered[] = {0, (static_cast<void>(fn(std::get<I>(t))), 0)...};
    (void)ordered;
}

template<class... T, class F>
void audit(std::tuple<T...>& t, F& fn) {
    visit(t, fn, std::index_sequence_for<T...>{});
}

bool run_case() {
    auto fields = std::make_tuple(12, 3L, 9u);
    std::string trace;
    auto log = [&](auto& x) {
        trace += std::to_string(x) + "/";
        ++x;
    };
    audit(fields, log);
    std::tuple<> empty;
    audit(empty, log);
    return trace == "12/3/9/" && fields == std::make_tuple(13, 4L, 10u);
}

int main() { return !run_case(); }
```

**Edges**　The leading zero keeps the array nonempty for an empty tuple. Changing the callback parameter to auto by value preserves the log and fails the tuple check. C++17 supports a comma fold. Earlier side effects survive if a later callback throws.

## IV. Practice

- 0 - [Expand get and generate the complete index pack.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/09-index-sequence/0.cpp)
- 1 - [Visit heterogeneous columns in order and mutate each original field, including the empty case.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/09-index-sequence/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp14/tests/09-index-sequence/0.cpp`

```bash
d2x checker cpp14-09-index-sequence-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 [apply](../cpp17/15-apply-invoke.md) invokes a callable with all fields. Index packs still handle projections.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
