<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/14-expression-templates.html
[English]: ./14-expression-templates.html

# Lazy Sums with Expression Templates

A caller wants one row from the sum of three columns. Expression templates encode operations as nested types and defer work until element access. This older template technique uses C++14 return type deduction here.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/auto) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/14-expression-templates.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/14-expression-templates/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Building intermediate arrays computes every row. Storing subexpressions lets us follow just one index through the inputs. A read counter makes evaluation timing visible.

## I. Basic usage and scenarios

Each `Column` leaf borrows an array and a counter. `Sum<L, R>` stores its children by value and requests the same row from both when indexed. The second call builds a `Sum<Sum<Column, Column>, Column>`.

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <array>
#include <cstddef>

struct Column {
    const std::array<int, 2>& values;
    int& reads;
    int operator[](std::size_t i) const {
        ++reads;
        return values[i];
    }
};

template<class L, class R>
struct Sum {
    L left;
    R right;
    int operator[](std::size_t i) const {
        return left[i] + right[i];
    }
};

template<class L, class R>
auto plus_columns(L a, R b) {
    return Sum<L, R>{a, b};
}

bool run_case() {
    int reads = 0;
    std::array<int, 2> a{{1, 4}}, b{{2, 5}}, c{{3, 6}};
    auto ab = plus_columns(Column{a, reads}, Column{b, reads});
    auto expr = plus_columns(ab, Column{c, reads});
    if (reads != 0 || expr[1] != 15 || reads != 3) return false;
    a[0] = 10;
    return expr[0] == 15 && reads == 6;
}

int main() { return !run_case(); }
```

**Trace the result**

Construction leaves the count at zero. Index 1 performs three reads and computes 4 + 5 + 6. After we change the first column, index 0 sees the new value and computes 10 + 2 + 3. The counter reaches six.

## II. Real-world case - MSVC STL `<ranges>`

[ranges · L7752-L7756](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/ranges#L7752-L7756) (abridged, with internal macros and names from the repository snapshot).

```cpp
        private:
            _NODISCARD constexpr auto _Dereference_closure() const noexcept {
                return [this](const auto&... _Itrs) noexcept(noexcept(_STD invoke(*_Parent->_Function,
                           *_Itrs...))) -> decltype(auto) { return _STD invoke(*_Parent->_Function, *_Itrs...); };
            }
```

The dereference helper in `zip_transform_view` likewise fetches current input elements on demand and passes them to a function object. The standard view expresses this idea through an iterator interface.

## III. Caveats

Copying nodes only copies lightweight descriptions. The arrays and counter must survive every read. Use valid indices and sums representable by `int`. Repeated reads repeat the computation, so caching may help.

## Advanced lab · Protect unread elements during in-place reversal

Readings arrive in chronological order. The export needs the newest first. `Reversed<E>` remaps indices and holds its child `E` by value. At the bottom, `Samples<N>` still borrows the original array. If the destination is that same array, the two access paths alias each other.

Suppose we assign `out[i] = expr[i]` directly. Follow the reads and writes for input `{7, 2, 3}`.

| Output index | Source index | Array after a direct write | Value read when staging writes |
| --- | --- | --- | --- |
| 0 | 2 | `{3, 2, 3}` | 3 |
| 1 | 1 | `{3, 2, 3}` | 2 |
| 2 | 0 | `{3, 2, 3}` | 7 |

By the third read the first write has overwritten the original `7`. The expression below stays lazy until `evaluate` computes the complete result and assigns it to the destination.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <type_traits>

template<std::size_t N>
struct Samples {
    static constexpr std::size_t size = N;
    const std::array<int, N>& data;
    int operator[](std::size_t i) const { return data[i]; }
};

template<class E>
struct Reversed {
    static constexpr std::size_t size = E::size;
    E child;
    int operator[](std::size_t i) const { return child[size - 1 - i]; }
};

template<class E>
auto backwards(E e) { return Reversed<E>{e}; }

template<std::size_t N, class E>
void evaluate(std::array<int, N>& out, const E& expr) {
    static_assert(N == E::size, "input and destination lengths must match");
    std::array<int, N> snapshot{};
    for (std::size_t i = 0; i < N; ++i)
        snapshot[i] = expr[i];
    out = snapshot;
}

bool run_case() {
    std::array<int, 3> a{{1, 2, 3}}, b{};
    auto reverse = backwards(Samples<3>{a});
    auto twice = backwards(reverse);
    static_assert(std::is_same<decltype(twice),
                  Reversed<Reversed<Samples<3>>>>::value, "nested nodes");
    a[0] = 7;
    evaluate(b, twice);
    if (b != a) return false;
    evaluate(a, reverse);
    if (a != std::array<int, 3>{{3, 2, 7}}) return false;
    evaluate(a, reverse);
    std::array<int, 0> empty{};
    evaluate(empty, backwards(Samples<0>{empty}));
    return a == b && empty.empty();
}

int main() { return !run_case(); }
```

**Isolate interference between reads and writes.** Remove the temporary and write directly. Two reversals compose to the identity mapping, so the separate destination `b` still passes. The first in-place reversal fails. That difference helps distinguish an indexing mistake from corruption caused by aliasing.

Each evaluation uses extra space for `N` integers. Swapping opposite ends would save space for reversal alone. Staging also works for other read orders. An empty array skips the loop, so the unsigned subtraction `size - 1 - i` never runs in that case. The extent check validates shapes. The source must still outlive evaluation.

## IV. Practice

- 0 - [Store both subexpressions during composition and add matching elements only on access.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/14-expression-templates/0.cpp)
- 1 - [Map indices through the reverse node, check the extent and stage all reads before writing back.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/14-expression-templates/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/14-expression-templates/0.cpp`

```bash
d2x checker templates-14-expression-templates-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

[C++14 return type deduction](../cpp14/02-return-type-deduction.md) hides the nested node type. Try replacing the named factory with a constrained addition operator.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
