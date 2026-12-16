<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp17/12-optional-init.html
[English]: ./12-optional-init.html

# Missing values, if initializers and optional

C++17 optional and if initializers distinguish a missing retry limit from an explicit zero.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/optional) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/12-optional-init.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/12-optional-init/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A zero sentinel accidentally enables retries. A const map prevents accidental insertion through subscript.

## I. Basic usage and scenarios

The iterator is visible in both branches. Returning an integer engages the result even for zero.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <optional>
#include <map>
#include <string>

std::optional<int> find_limit(const std::map<std::string, int>& m,
                              const std::string& key) {
    if (auto it = m.find(key); it != m.end()) return it->second;
    return std::nullopt;
}

bool run_case() {
    const std::map<std::string, int> limits{{"retry", 0}};
    auto zero = find_limit(limits, "retry");
    auto absent = find_limit(limits, "delay");
    return zero && *zero == 0 && !absent
        && zero.value_or(5) == 0 && absent.value_or(5) == 5;
}

int main() { return !run_case(); }
```

**Trace the result**

Testing zero checks presence. Testing its dereferenced value checks the integer and requires presence.

## II. Real-world case - MSVC STL `<optional>`

[optional · L511-L516](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/optional#L511-L516) (abridged, with internal macros and names from the repository snapshot).

```cpp
        if (this->_Has_value) {
            return static_cast<const _Ty&>(this->_Value);
        }

        return static_cast<remove_cv_t<_Ty>>(_STD forward<_Ty2>(_Right));
    }
```

value_or returns by value from either stored data or the converted fallback.

## III. Caveats

Function arguments are evaluated even on a hit. Use a conditional for expensive fallback work. Calling value on an empty optional throws.

## IV. Practice

- 0 - [Distinguish a missing key from an explicit zero and apply the default only to the former.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/12-optional-init/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp17/tests/12-optional-init/0.cpp`

```bash
d2x checker cpp17-12-optional-init-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++17 switch also supports an initializer. For multiple outcomes see [variant](./16-variant.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
