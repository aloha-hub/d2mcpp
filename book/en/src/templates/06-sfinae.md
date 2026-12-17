<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/06-sfinae.html
[English]: ./06-sfinae.html

# Expression SFINAE

Try to clear an object. If it supports `clear()`, perform the operation and report success. Otherwise leave it alone. C++11 extended expression SFINAE so that the call itself can serve as a probe.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/sfinae) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/06-sfinae.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/06-sfinae/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Putting an unconditional `x.clear()` inside a selected function body produces an error for integers. Checking the expression in the candidate declaration gives a fallback overload a chance.

## I. Basic usage and scenarios

First consider the second argument, `0`. It matches `int` exactly and needs a conversion to `long`. In the preferred overload's trailing return type, `decltype` checks the call on the left. The right operand of the built-in comma operator fixes the result type at `bool`.

<!-- cpp-check: std=c++11 mode=run -->
```cpp

struct Counter {
    int n;
    void clear() { n = 0; }
};
struct Token { int clear() { return 1; } };

template<class T>
auto try_clear(T& x, int) -> decltype(static_cast<void>(x.clear()), bool{}) {
    x.clear();
    return true;
}

template<class T>
bool try_clear(T&, long) { return false; }

bool run_case() {
    Counter c{7};
    const Counter locked{8};
    int scalar = 9;
    Token token;
    return try_clear(c, 0) && c.n == 0 && try_clear(token, 0)
        && !try_clear(locked, 0) && locked.n == 8
        && !try_clear(scalar, 0) && scalar == 9;
}

int main() { return !run_case(); }
```

**Trace the result**

`Counter` resets to zero. `Token` returns an integer, which we discard. For the const counter and the integer, substitution into the return type fails, leaving only the `long` overload. The call inside `decltype` never executes.

## II. Real-world case - MSVC STL `<xutility>`

[xutility · L2205-L2209](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L2205-L2209) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Container>
_NODISCARD _CONSTEXPR17 auto begin(const _Container& _Cont) noexcept(noexcept(_Cont.begin()))
    -> decltype(_Cont.begin()) {
    return _Cont.begin();
}
```

`begin` puts the call on a const container in its trailing return type. A valid call supplies the member's actual return type. Our probe goes one step further and produces a uniform `bool`.

## III. Caveats

Casting the left operand to `void` avoids a user-defined comma operator. SFINAE covers failures in the immediate substitution context. Errors inside other template instantiations may still stop compilation.

## Advanced lab · Read queue depth in priority order

A monitor reads several generations of queues. A valid depth lies between `0` and `INT_MAX`. The value `-1` signals an unavailable reading. Prefer the new `pending()` over the legacy `count()`. Some old queues also have a notification method called `pending()` that returns `void`.

Separate two decisions. First, test the complete conversion in the return type and discard candidates that fail substitution. Then rank the remaining overloads. `Rank<2>` derives from `Rank<1>`, which derives from `Rank<0>`. With `Rank<2>{}` as the argument, an exact match wins, followed by conversion to the nearer base.

| Object | Rank 2 | Rank 1 | Selected call |
| --- | --- | --- | --- |
| `Modern` | Viable | Viable | Rank 2 returns 0 |
| `Legacy` | Cannot convert `void` to `int` | Viable | Rank 1 returns 3 |
| `MutableOnly` | Requires a mutable object | Missing member | Rank 0 returns -1 |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <type_traits>

template<int N> struct Rank : Rank<N - 1> {};
template<> struct Rank<0> {};

template<class T>
auto pending(const T& q, Rank<2>) -> decltype(static_cast<int>(q.pending())) {
    return static_cast<int>(q.pending());
}

template<class T>
auto pending(const T& q, Rank<1>) -> decltype(static_cast<int>(q.count())) {
    return static_cast<int>(q.count());
}

template<class T>
int pending(const T&, Rank<0>) { return -1; }

struct Modern {
    mutable int reads;
    short pending() const { ++reads; return 0; }
    int count() const { return 42; }
};

struct Legacy {
    void pending() const {}
    int count() const { return 3; }
};

struct MutableOnly { int pending() { return 5; } };

bool run_case() {
    Modern q{0};
    using Start = Rank<2>;
    static_assert(std::is_same<decltype(pending(q, Start{})), int>::value,
                  "normalize the result");
    return pending(q, Start{}) == 0 && q.reads == 1
        && pending(Legacy{}, Start{}) == 3
        && pending(MutableOnly{}, Start{}) == -1 && pending(7, Start{}) == -1;
}

int main() { return !run_case(); }
```

**Locate a hard error.** Change only the rank 2 return type to `decltype(q.pending(), int{})`. The notification method on `Legacy` now passes the probe. The conversion fails later, when the compiler instantiates the body. Check whether the diagnostic points into the declaration or the body to see where substitution stopped protecting the call.

The final `reads` count is 1 because the probe never executes a member function. The expression check leaves the actual range guarantee to the queue. A source with larger counts would need a range check before conversion.

## IV. Practice

- 0 - [Probe the clear call in the trailing return type, discard its result and produce bool.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/06-sfinae/0.cpp)
- 1 - [Build three priority tags and test conversion to int for pending and count on a const queue.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/06-sfinae/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/06-sfinae/0.cpp`

```bash
d2x checker templates-06-sfinae-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare [conditional overloads](../cpp11/21-sfinae.md). The [detection idiom](./15-detection-idiom.md) will turn similar checks into reusable predicates.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
