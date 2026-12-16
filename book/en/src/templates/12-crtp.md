<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/12-crtp.html
[English]: ./12-crtp.html

# Sharing Behavior with CRTP

A word and a fixed pair both need index validation. The curiously recurring template pattern (CRTP) passes a derived class to its own base template. C++98 already had the necessary template machinery.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/crtp) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/12-crtp.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/12-crtp/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Each type knows its length. They share the same bounds rule. The base supplies `contains` and each derived class supplies only `length`.

## I. Basic usage and scenarios

Substitute `Word` for `Derived` in `Word : Bounds<Word>`. When `contains` is called, the base member casts `*this` back to a const derived reference and calls its `length()`. No virtual call is required.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <string>
#include <cstddef>

template<class Derived>
class Bounds {
    friend Derived;
    Bounds() = default;
    Bounds(const Bounds&) = default;
    ~Bounds() = default;
public:
    bool contains(unsigned i) const {
        const auto& self = static_cast<const Derived&>(*this);
        return i < self.length();
    }
};

struct Word : Bounds<Word> {
    std::string text;
    explicit Word(std::string s) : text(s) {}
    std::size_t length() const { return text.size(); }
};

struct Pair : Bounds<Pair> {
    Pair() {}
    unsigned length() const { return 2; }
};

bool run_case() {
    const Word word("abc");
    return word.contains(2) && !word.contains(3) && !Word("").contains(0)
        && Pair().contains(1) && !Pair().contains(2);
}

int main() { return !run_case(); }
```

**Trace the result**

A three-character word accepts index 2 and rejects 3. An empty word rejects even 0. `Pair` reuses the rule with its own fixed length of two.

## II. Real-world case - MSVC STL `<xutility>`

[xutility · L3910-L3917](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L3910-L3917) (abridged, with internal macros and names from the repository snapshot).

```cpp
        _NODISCARD constexpr const _Derived& _Cast() const noexcept {
            static_assert(derived_from<_Derived, view_interface>,
                "view_interface's template argument D must derive from view_interface<D> "
                "(N4950 [view.interface.general]/2).");
            static_assert(view<_Derived>,
                "view_interface's template argument must model the view concept (N4950 [view.interface.general]/2).");
            return static_cast<const _Derived&>(*this);
        }
```

In `view_interface`, `_Cast` asserts the inheritance and view requirements before performing the same cast to a const derived reference.

## III. Caveats

The base subobject must belong to an actual instance of the target derived class. Private construction and destruction with friendship limit standalone objects and slicing here. Avoid calling derived operations from base constructors before the required members are ready.

## IV. Practice

- 0 - [Pass Word to its base, recover a const derived reference and check the exclusive upper bound.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/12-crtp/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/12-crtp/0.cpp`

```bash
d2x checker templates-12-crtp-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++20 `std::ranges::view_interface` uses this pattern. Next we inject replaceable behavior with a [policy object](./13-policy-based-design.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
