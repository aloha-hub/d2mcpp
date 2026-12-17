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

## Advanced lab · Wait for a complete derived type

Logs and numeric series both need a preview of their first few entries. The base handles iteration and copying. Each derived class provides `value_type`, `size()` and `read(i)`. Before placing `using Item = typename Derived::value_type;` at class scope, trace the definition of `Message`.

1. At `Message : Preview<Message>` the compiler needs to instantiate the base. `Message` is still incomplete. Its `value_type` declaration has yet to appear.
2. The base can declare `auto take(...) const` and defer return type deduction. C++14 supports this for ordinary functions.
3. The call `m.take(2)` in `run_case` instantiates the member body. Now `Message::value_type` is available. The local container and the return type both become `std::vector<char>`.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <cstddef>
#include <string>
#include <type_traits>
#include <vector>

template<class Derived>
class Preview {
    friend Derived;
    Preview() = default;
    Preview(const Preview&) = default;
    ~Preview() = default;
public:
    auto take(std::size_t limit) const {
        using Item = typename Derived::value_type;
        const auto& source = static_cast<const Derived&>(*this);
        std::vector<Item> result;
        for (std::size_t i = 0; i < limit && i < source.size(); ++i)
            result.push_back(source.read(i));
        return result;
    }
};

struct Message : Preview<Message> {
    using value_type = char;
    std::string text;
    explicit Message(std::string s) : text(s) {}
    std::size_t size() const { return text.size(); }
    char read(std::size_t i) const { return text[i]; }
};

struct Readings : Preview<Readings> {
    using value_type = short;
    short data[2];
    Readings() : data{4, 9} {}
    std::size_t size() const { return 2; }
    short read(std::size_t i) const { return data[i]; }
};

bool run_case() {
    Message m("log");
    const Readings r;
    auto chars = m.take(2);
    auto nums = r.take(9);
    static_assert(std::is_same<decltype(chars), std::vector<char>>::value, "text");
    static_assert(std::is_same<decltype(nums), std::vector<short>>::value, "samples");
    m.text[0] = 'X';
    return chars == std::vector<char>{'l', 'o'} && nums == std::vector<short>{4, 9}
        && r.take(0).empty() && Message("").take(3).empty();
}

int main() { return !run_case(); }
```

**Check instantiation timing.** Lift `using Item` to the line below `public:` and locate the base instantiation in the diagnostic. An explicit `std::vector<typename Derived::value_type> take(...)` also brings the lookup forward. The keyword `typename` identifies a type name but cannot make an undeclared member visible.

`Readings` receives a request for nine entries. The second loop condition limits the read to two. Because a preview copies its elements, the first character remains `'l'` after the source changes. A view would require a new lifetime agreement with the source.

## IV. Practice

- 0 - [Pass Word to its base, recover a const derived reference and check the exclusive upper bound.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/12-crtp/0.cpp)
- 1 - [Deduce the result of take and recover both the element type and a const derived reference inside its body.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/12-crtp/1.cpp)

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
