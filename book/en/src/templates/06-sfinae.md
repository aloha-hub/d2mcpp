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

## IV. Practice

- 0 - [Probe the clear call in the trailing return type, discard its result and produce bool.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/06-sfinae/0.cpp)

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
