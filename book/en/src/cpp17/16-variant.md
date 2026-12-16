<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp17/16-variant.html
[English]: ./16-variant.html

# Typed messages with variant and visit

C++17 variant and visit model increment and reset commands with distinct payloads.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/variant) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/16-variant.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/16-variant/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Reset needs no amount. An empty type removes that invalid argument. A closed command set helps enforce coverage.

## I. Basic usage and scenarios

Store the state reference in the visitor. Each overload takes one command. get_if returns null on mismatch.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <variant>

struct Add { int amount; };
struct Clear {};
using Command = std::variant<Add, Clear>;

struct Execute {
    int& total;
    void operator()(Add a) const { total += a.amount; }
    void operator()(Clear) const { total = 0; }
};

bool run_case() {
    int total = 4;
    Command cmd = Add{3};
    std::visit(Execute{total}, cmd);
    if (total != 7 || !std::holds_alternative<Add>(cmd)) return false;
    cmd = Clear{};
    std::visit(Execute{total}, cmd);
    return total == 0 && std::get_if<Add>(&cmd) == nullptr;
}

int main() { return !run_case(); }
```

**Trace the result**

Four becomes seven and then zero. Try adding a Pause alternative without providing its handler.

## II. Real-world case - MSVC STL `<variant>`

[variant · L1154-L1159](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/variant#L1154-L1159) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty, class... _Types>
_NODISCARD constexpr bool holds_alternative(const variant<_Types...>& _Var) noexcept {
    // true iff _Var holds alternative _Ty
    constexpr size_t _Idx = _Meta_find_unique_index<variant<_Types...>, _Ty>::value;
    if constexpr (_Idx != _Meta_npos) {
        return _Var.index() == _Idx;
```

A unique type maps to an index compared with the active index. Wrap duplicate types in distinct domain types.

## III. Caveats

All combinations must be callable with consistent result types and categories. A throwing transition can leave a valueless variant and visit will then throw. Shared mutation still needs synchronization.

## IV. Practice

- 0 - [Dispatch a command and verify the active alternative.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/16-variant/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp17/tests/16-variant/0.cpp`

```bash
d2x checker cpp17-16-variant-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare [optional](./12-optional-init.md) and send messages through a [mailbox](../concurrency/14-mailbox.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
