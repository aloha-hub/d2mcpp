<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp17/15-apply-invoke.html
[English]: ./15-apply-invoke.html

# Calling members with apply and invoke

C++17 apply unpacks arguments and invoke unifies ordinary and member calls.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/apply) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/15-apply-invoke.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/15-apply-invoke/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A pointer to member cannot use ordinary function-call syntax. Its first argument identifies the receiver.

## I. Basic usage and scenarios

make_tuple unwraps ref into a reference. Mutate the original through a method and access the same field through a member pointer.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <functional>
#include <tuple>
#include <utility>

struct Total {
    int sum = 0;
    int add(int x) { return sum += x; }
};

bool run_case() {
    Total t;
    auto args = std::make_tuple(std::ref(t), 5);
    int result = std::apply(&Total::add, args);
    auto& field = std::invoke(&Total::sum, t);
    ++field;
    return result == 5 && t.sum == 6 && &field == &t.sum;
}

int main() { return !run_case(); }
```

**Trace the result**

The call returns five. The reference increments the field to six. Without ref the method still returns five but changes a copy.

## II. Real-world case - MSVC STL `<tuple>`

[tuple · L1237-L1240](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/tuple#L1237-L1240) (abridged, with internal macros and names from the repository snapshot).

```cpp
constexpr decltype(auto) _Apply_impl(_Callable&& _Obj, _Tuple&& _Tpl, index_sequence<_Indices...>)
    noexcept(noexcept(_STD invoke(_STD forward<_Callable>(_Obj), _STD get<_Indices>(_STD forward<_Tuple>(_Tpl))...))) {
    return _STD invoke(_STD forward<_Callable>(_Obj), _STD get<_Indices>(_STD forward<_Tuple>(_Tpl))...);
}
```

Read get, expansion, forward and invoke in turn. Compare the [C++14 projection](../cpp14/09-index-sequence.md).

## III. Caveats

References do not extend lifetime. Moving a tuple to consume a unique pointer typically makes the task single-use.

## IV. Practice

- 0 - [Preserve the receiver and unpack arguments before retrieving the member reference.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/15-apply-invoke/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp17/tests/15-apply-invoke/0.cpp`

```bash
d2x checker cpp17-15-apply-invoke-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 is_invocable checks a call form. Also check ownership in a [thread pool](../concurrency/08-thread-pool.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
