<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp11/45-dependent-names.html
[English]: ./45-dependent-names.html

# Dependent names with typename and template

A generic decoder can fail at a less-than sign after replacing a concrete class with a template parameter. We use a C++11 type alias to explore older parsing rules.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/dependent_name) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp11/45-dependent-names.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/45-dependent-names/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Before F is known, a qualified name followed by an asterisk can start a declaration or a multiplication.

## I. Basic usage and scenarios

typename identifies a dependent type. The template disambiguator after member access introduces template arguments.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
template<class T>
struct Field {
    using value_type = T;
    T value;
    template<class U> U read() const { return static_cast<U>(value); }
};

template<class F>
long decode(const F& field) {
    typename F::value_type raw = field.value;
    return raw > 0 ? field.template read<long>() : 0L;
}

bool run_case() {
    return decode(Field<int>{-1}) == 0 && decode(Field<short>{9}) == 9;
}

int main() { return !run_case(); }
```

**Trace the result**

A negative input returns zero and a positive input calls read<long>(). Both operands of this ordinary conditional must be well formed even if only one runs.

## II. Real-world case - MSVC STL `<iterator>`

[iterator · L40-L43](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/iterator#L40-L43) (abridged, with internal macros and names from the repository snapshot).

```cpp
    _CONSTEXPR20 back_insert_iterator& operator=(const typename _Container::value_type& _Val) {
        container->push_back(_Val);
        return *this;
    }
```

The insertion iterator takes a container element. Its declaration names the type before a concrete container is available.

## III. Caveats

For a dependent base use `this->template read<long>()` to make lookup dependent. Disambiguation alone cannot supply a missing member.

## IV. Practice

- 0 - [Disambiguate the local type and the member template call.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/45-dependent-names/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp11/tests/45-dependent-names/0.cpp`

```bash
d2x checker cpp11-45-dependent-names-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++20 relaxes some type-only contexts. Continue with [detection](../cpp17/14-detection.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
