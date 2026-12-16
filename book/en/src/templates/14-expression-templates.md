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

## IV. Practice

- 0 - [Store both subexpressions during composition and add matching elements only on access.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/14-expression-templates/0.cpp)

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
