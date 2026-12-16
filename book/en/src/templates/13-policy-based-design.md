<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/13-policy-based-design.html
[English]: ./13-policy-based-design.html

# Policy-Based Design

Keep one preferred item from a stream of integers. Policy-based design makes the comparison rule a template parameter. C++98 container adaptors already offered similar customization.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/priority_queue) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/13-policy-based-design.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/13-policy-based-design/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

We can test the update algorithm separately from its preference rule. The algorithm stores the winner. A policy decides whether to replace it and can carry runtime configuration.

## I. Basic usage and scenarios

Define `prefer(a, b)` to mean that `a` wins. Defaulting to `less` retains the minimum. Choosing `greater` retains the maximum. Our custom policy stores a divisor.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <functional>
#include <initializer_list>

template<class Prefer = std::less<int>>
struct Best {
    int value;
    Prefer prefer;
    explicit Best(int seed, Prefer p = Prefer{}) : value(seed), prefer(p) {}
    void offer(int candidate) {
        if (prefer(candidate, value)) value = candidate;
    }
};

struct ByRemainder {
    int divisor;
    bool operator()(int a, int b) const {
        return a % divisor < b % divisor;
    }
};

bool run_case() {
    Best<> low(8);
    Best<std::greater<int>> high(8);
    Best<ByRemainder> custom(8, ByRemainder{5});
    for (int x : {2, 11, 6}) {
        low.offer(x);
        high.offer(x);
        custom.offer(x);
    }
    return low.value == 2 && high.value == 11 && custom.value == 11;
}

int main() { return !run_case(); }
```

**Trace the result**

Modulo 5, the seed 8 has remainder 3. The next remainders are 2, 1 and 1. The final 6 ties with 11, so strict comparison keeps the earlier 11. Try a divisor of 3 and predict the winner.

## II. Real-world case - MSVC STL `<queue>`

[queue · L239-L247](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/queue#L239-L247) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty, class _Container = vector<_Ty>, class _Pr = less<typename _Container::value_type>>
class priority_queue {
public:
    using value_type      = typename _Container::value_type;
    using reference       = typename _Container::reference;
    using const_reference = typename _Container::const_reference;
    using size_type       = typename _Container::size_type;
    using container_type  = _Container;
    using value_compare   = _Pr;
```

`priority_queue` also parameterizes the container and comparator and exposes `value_compare`. Its default top is the maximum. Check how the comparator relates to the output position in each algorithm.

## III. Caveats

The remainder example assumes a positive divisor and nonnegative input. Sorting policies also need strict weak ordering. Replacing less-than with less-than-or-equal would break that requirement.

## IV. Practice

- 0 - [Choose the default and reverse comparators, then invoke the stored policy with the candidate first.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/13-policy-based-design/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/13-policy-based-design/0.cpp`

```bash
d2x checker templates-13-policy-based-design-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++14 [generic lambdas](../cpp14/00-generic-lambdas.md) can also serve as policies. A named policy can expose configuration fields directly.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
