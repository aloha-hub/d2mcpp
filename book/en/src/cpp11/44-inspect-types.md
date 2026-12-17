<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp11/44-inspect-types.html
[English]: ./44-inspect-types.html

# Inspecting types with decltype and is_same

C++11 introduced decltype and is_same. Use them to explain why two sevens in the debugger permit different operations. See Effective Modern C++ Items 1-4 and 28.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/is_same) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp11/44-inspect-types.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/44-inspect-types/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

typeid discards top-level cv and reference distinctions. Its name format varies. For an exploratory diagnostic, declare an incomplete Show<T> and instantiate Show<decltype(alias)> locally. Remove the deliberate error and record the result with static_assert.

## I. Basic usage and scenarios

Predict T, the parameter declaration, and the value category of its name separately. An extra pair of parentheses selects expression rules.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <type_traits>

template<class T>
bool inspect(T&& x) {
    using Param = decltype(x);
    using Expr = decltype((x));
    return std::is_same<Param, T&&>::value
        && std::is_same<Expr, T&>::value;
}

bool run_case() {
    const int n = 7;
    auto copy = n;
    auto& alias = n;
    static_assert(std::is_same<decltype(copy), int>::value, "copy");
    static_assert(std::is_same<decltype(alias), const int&>::value, "alias");
    return inspect(n) && inspect(7);
}

int main() { return !run_case(); }
```

**Trace the result**

With n, T is const int& and both types collapse to const int&. With 7, T is int and the two results are int&& and int&. Checking only lvalues would miss an error.

## II. Real-world case - MSVC STL `<xtr1common>`

[xtr1common · L77-L78](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L77-L78) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty1, class _Ty2>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS is_same : bool_constant<__is_same(_Ty1, _Ty2)> {};
```

This Clang branch uses an intrinsic. The public value tests identity, even when conversion would succeed.

## III. Caveats

Try const int a[3]{}. A value copy with auto produces a pointer. An auto& binding preserves the array bound.

## Advanced lab · Writable member access through decltype

A table editor must update an ordinary row and only read a const row. Predict the two return types before compiling.

| Observation | Mutable row | Const row | Rule |
| --- | --- | --- | --- |
| `decltype(row.id)` | `int` | `int` | Unparenthesized member access takes the declaration |
| `decltype((row.id))` | `int&` | `const int&` | Lvalue access retains qualification |
| `auto saved = row.id` | `int` | `int` | Copy the current value |

The trailing return type can name the parameter. T absorbs const in the second call. The lvalue parameter also rejects a temporary record.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <type_traits>
#include <utility>

struct Record { int id; };

template<class T>
auto read_id(T& row) -> decltype((row.id)) {
    return row.id;
}

bool run_case() {
    Record row{7};
    const Record& frozen = row;
    static_assert(std::is_same<decltype(frozen.id), int>::value,
                  "declared member type");
    static_assert(std::is_same<decltype(read_id(frozen)), const int&>::value,
                  "preserve const");
    static_assert(std::is_same<decltype(read_id(row)), int&>::value,
                  "preserve lvalue");
    int backup = read_id(row);
    read_id(row) = 9;
    return &read_id(frozen) == &row.id && backup == 7 && frozen.id == 9;
}

int main() { return !run_case(); }
```

**Trace**　The backup remains seven after the write. The alias observes nine. Remove the outer parentheses from the return type and inspect the first failed assertion. Address identity checks which object was returned.

A forwarding interface accepting a temporary would also require a lifetime argument. Review [forwarding](../templates/09-perfect-forwarding.md).

## IV. Practice

- 0 - [Supply the declared parameter, named expression and copy types.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/44-inspect-types/0.cpp)
- 1 - [Preserve mutability and distinguish a member declaration from an expression.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/44-inspect-types/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp11/tests/44-inspect-types/0.cpp`

```bash
d2x checker cpp11-44-inspect-types-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 adds is_same_v. See [perfect forwarding](./20-perfect-forwarding.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
