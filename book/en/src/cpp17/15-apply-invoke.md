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

## Advanced lab · Move a payload while preserving receiver identity

Task storage can borrow an inbox while owning a payload. Start with a synchronous call to isolate ownership.

| Field | Stored type | Access through an rvalue tuple |
| --- | --- | --- |
| Receiver | `Inbox&` | Reference collapsing retains an lvalue |
| Payload | `unique_ptr<int>` | An rvalue reference initializes the by-value parameter |

make_tuple unwraps std::ref. apply passes the elements with their corresponding categories to invoke.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <tuple>
#include <functional>
#include <memory>
#include <utility>
#include <type_traits>

struct Inbox {
    int sum = 0;
    int accept(std::unique_ptr<int> payload) {
        if (!payload) return -1;
        sum += *payload;
        return sum;
    }
};

bool run_case() {
    Inbox box;
    auto args = std::make_tuple(std::ref(box), std::make_unique<int>(8));
    using Bundle = decltype(args);
    static_assert(std::is_same_v<std::tuple_element_t<0, Bundle>, Inbox&>);
    static_assert(!std::is_copy_constructible_v<Bundle>);
    auto deliver = &Inbox::accept;
    int first = std::apply(deliver, std::move(args));
    if (first != 8 || box.sum != 8 || std::get<1>(args)) return false;
    return std::apply(deliver, std::move(args)) == -1 && box.sum == 8;
}

int main() { return !run_case(); }
```

**Second call**　The first parameter initialization consumes the pointer. The second call sees a null payload, returns minus one and leaves the sum at eight. This uses the unique_ptr contract and the explicit null check. Without ref a copy could receive the addition. For asynchronous work ensure receiver lifetime, as in the [pool](../projects/03-thread-pool.md).

## IV. Practice

- 0 - [Preserve the receiver and unpack arguments before retrieving the member reference.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/15-apply-invoke/0.cpp)
- 1 - [Deliver a unique payload exactly once and update the original inbox.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/15-apply-invoke/1.cpp)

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
