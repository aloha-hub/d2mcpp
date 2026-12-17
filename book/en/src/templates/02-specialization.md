<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/02-specialization.html
[English]: ./02-specialization.html

# Full and Partial Specialization

A report gives each scalar one column and each array one column per element. By convention `char[4]` represents a single identifier. Class template specialization, available in C++98, can express all three rules.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/partial_specialization) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/02-specialization.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/02-specialization/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

An ordinary type needs a default. An array exposes a bound, while a particular identifier format carries its own meaning. Type patterns show exactly where each rule applies.

## I. Basic usage and scenarios

Define a primary template, then partially specialize it for `T[N]`. Both the element type and the bound remain variable. The full specialization starts with `template<>` because all arguments are fixed.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>

template<class T>
struct Columns { static constexpr std::size_t count = 1; };

template<class T, std::size_t N>
struct Columns<T[N]> { static constexpr std::size_t count = N; };

template<>
struct Columns<char[4]> { static constexpr std::size_t count = 1; };

bool run_case() {
    static_assert(Columns<int[4]>::count == 4, "four independent samples");
    static_assert(Columns<char[4]>::count == 1, "one identifier");
    return Columns<int>::count == 1 && Columns<char[3]>::count == 3
        && Columns<const char[4]>::count == 4;
}

int main() { return !run_case(); }
```

**Trace the result**

`int[4]` and `char[3]` match the array pattern and yield 4 and 3. Exactly `char[4]` uses the full specialization. `const char[4]` still matches the array pattern with `T = const char`.

## II. Real-world case - MSVC STL `<type_traits>`

[type_traits · L144-L157](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits#L144-L157) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS remove_extent { // remove array extent
    using type = _Ty;
};

template <class _Ty, size_t _Ix>
struct remove_extent<_Ty[_Ix]> {
    using type = _Ty;
};

template <class _Ty>
struct remove_extent<_Ty[]> {
    using type = _Ty;
};
```

The primary `remove_extent` preserves its input. Two partial specializations peel off one outer dimension for arrays of known and unknown bound.

## III. Caveats

Declare the full specialization before the first use that would trigger implicit instantiation. Function templates cannot be partially specialized. Consider overloads when a function needs different behavior for different argument shapes.

## Advanced lab · Resolve overlapping partial specializations

A dashboard has two independent layout rules. Narrow screens use `Compact` to omit field names. Integer readings wrapped in `Metres<T>` need a unit. Imagine writing just these two specializations. Can the compiler pick a unique rule for eight metres on a narrow screen?

| Arguments | Matches style | Matches unit | Desired output |
| --- | --- | --- | --- |
| `int, Full` | No | No | `value=8` |
| `int, Compact` | Yes | No | `8` |
| `Metres<int>, Full` | No | Yes | `length=8 m` |
| `Metres<int>, Compact` | Yes | Yes | `8m` |

The last row calls for partial ordering. The style rule accepts plain integers. The unit rule accepts the full layout. Each accepts arguments the other excludes, so neither one wins.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <string>
#include <type_traits>

struct Full {};
struct Compact {};
template<class T> struct Metres { T value; };

template<class T, class Style>
struct Label {
    static std::string show(T n) { return "value=" + std::to_string(n); }
};

template<class T>
struct Label<T, Compact> {
    static std::string show(T n) { return std::to_string(n); }
};

template<class T, class Style>
struct Label<Metres<T>, Style> {
    static std::string show(Metres<T> m) {
        return "length=" + std::to_string(m.value) + " m";
    }
};

template<class T>
struct Label<Metres<T>, Compact> {
    static std::string show(Metres<T> m) {
        return std::to_string(m.value) + "m";
    }
};

bool run_case() {
    using ShortLabel = Label<Metres<int>, Compact>;
    static_assert(std::is_same<decltype(&ShortLabel::show),
                  std::string (*)(Metres<int>)>::value, "accept a tagged value");
    return Label<int, Full>::show(8) == "value=8"
        && Label<int, Compact>::show(8) == "8"
        && Label<Metres<int>, Full>::show({8}) == "length=8 m"
        && ShortLabel::show({8}) == "8m"
        && Label<Metres<long>, Compact>::show({0L}) == "0m";
}

int main() { return !run_case(); }
```

**Reproduce the ambiguity.** Temporarily remove the final specialization. Locate the first use that needs `ShortLabel::show` and follow the diagnostic back to the two competing definitions. Swapping their declaration order leaves the ambiguity intact.

`Label<Metres<T>, Compact>` constrains both dimensions. Every match also satisfies both earlier rules, making this pattern more specialized. The zero reading uses `long` to catch a fix that explicitly specializes only `int`. Each specialization supplies its own `show` because members of the primary template do not carry over automatically.

## IV. Practice

- 0 - [Extract the array bound and map a four-element char array to a single column.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/02-specialization/0.cpp)
- 1 - [Match compact labels, readings with units and the intersection of those two rules.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/02-specialization/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/02-specialization/0.cpp`

```bash
d2x checker templates-02-specialization-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++14 [variable templates](../cpp14/04-variable-templates.md) also support partial specialization. Next we refer to a template result from inside another template.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
