<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/03-dependent-names.html
[English]: ./03-dependent-names.html

# Disambiguating Dependent Names

A cache selects storage through a template parameter. How do we declare a member whose type comes from that policy? This combines dependent names from C++98 with C++11 alias templates.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/dependent_name) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/03-dependent-names.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/03-dependent-names/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

When parsing `Cache`, the compiler does not yet know `S`. The name `Block` could denote an ordinary member and `<` could mean less than. Ordinary unqualified lookup at definition time also skips dependent bases.

## I. Basic usage and scenarios

Qualify the lookup with `S::`. The keyword `template` identifies a name taking template arguments, while `typename` marks the complete qualified name as a type. Substitute `Storage<long>` and 2 to read the declaration as `std::array<long, 2> slots{}`.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <type_traits>

template<class T>
struct Storage {
    template<std::size_t N>
    using Block = std::array<T, N>;
};

template<class S, std::size_t N>
struct Cache : S {
    typename S::template Block<N> slots{};
};

bool run_case() {
    Cache<Storage<long>, 2> a;
    Cache<Storage<char>, 0> b;
    static_assert(std::is_same<decltype(a.slots), std::array<long, 2>>::value,
                  "use the storage policy");
    a.slots[1] = 9;
    return a.slots[0] == 0 && a.slots[1] == 9 && b.slots.empty();
}

int main() { return !run_case(); }
```

**Trace the result**

`slots{}` initializes both numbers to zero. Writing 9 into the second leaves the first intact. The other specialization uses `char` and length zero and still supports `empty()`.

## II. Real-world case - MSVC STL `<functional>`

[functional · L1234-L1239](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/functional#L1234-L1239) (abridged, with internal macros and names from the repository snapshot).

```cpp
    template <class _Fx, typename _Mybase::template _Enable_if_callable_t<_Fx, function> = 0>
    function(_Fx&& _Func) {
        static_assert(is_copy_constructible_v<decay_t<_Fx>>,
            "The target function object type must be copy constructible (N4988 [func.wrap.func.con]/10.1).");
        this->_Reset(_STD forward<_Fx>(_Func));
    }
```

A `function` constructor selects an alias template from its dependent base `_Mybase`. Locate the name after `template` first, then read the entire expression after `typename` as a type.

## III. Caveats

C++20 allows `typename` to be omitted in some type-only contexts. We keep it for older standards. Neither keyword supplies a missing `Block` definition.

## IV. Practice

- 0 - [Mark the member template and the resulting type in the qualified name.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/03-dependent-names/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/03-dependent-names/0.cpp`

```bash
d2x checker templates-03-dependent-names-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare a [member template call](../cpp11/45-dependent-names.md) with [alias templates](../cpp11/14-type-alias.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
