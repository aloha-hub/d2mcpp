<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp11/46-tag-dispatch.html
[English]: ./46-tag-dispatch.html

# Tag dispatch for forwarding interfaces

C++11 traits and forwarding references let one lookup accept IDs and names. See Items 26-28.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/is_integral) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp11/46-tag-dispatch.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/46-tag-dispatch/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A forwarding overload matches a short exactly. An int overload needs a promotion. Classify before choosing an implementation.

## I. Basic usage and scenarios

Decay only the classification type. Compute an integral tag and forward the original argument alongside a tag object.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <string>
#include <type_traits>
#include <utility>

int resolve(int id, std::true_type) { return id; }
int resolve(const std::string& s, std::false_type) {
    return s == "blue" ? 7 : -1;
}

template<class T>
int lookup(T&& x) {
    using Plain = typename std::decay<T>::type;
    using Tag = typename std::is_integral<Plain>::type;
    return resolve(std::forward<T>(x), Tag{});
}

bool run_case() {
    const short id = 3;
    return lookup(id) == 3 && lookup(9) == 9
        && lookup("blue") == 7 && lookup(std::string("red")) == -1;
}

int main() { return !run_case(); }
```

**Trace the result**

The const short lvalue deduces a reference. Decay produces short, so the ID branch wins. String literals select the name branch.

## II. Real-world case - MSVC STL `<xtr1common>`

[xtr1common · L46-L47](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L46-L47) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD using true_type  = bool_constant<true>;
_EXPORT_STD using false_type = bool_constant<false>;
```

These aliases represent distinct class types. Two bool values could not distinguish these overloads by type.

## III. Caveats

bool and characters also count as integral. This example assumes representable IDs and valid names. Validate external inputs. Use [SFINAE](./21-sfinae.md) to remove a candidate.

## IV. Practice

- 0 - [Decay the classification type and construct the correct tag.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/46-tag-dispatch/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp11/tests/46-tag-dispatch/0.cpp`

```bash
d2x checker cpp11-46-tag-dispatch-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++14 adds decay_t. C++17 offers [if constexpr](../cpp17/01-if-constexpr.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
