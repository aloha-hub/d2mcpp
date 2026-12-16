<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/17-template-project.html
[English]: ./17-template-project.html

# Project — A Fixed-Width Report Writer

Combine a sensor code, reading and status into a complete record. Types determine width, alignment and padding. Text arrives at runtime. This project uses C++17 folds and `std::optional`.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/fold) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/17-template-project.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/17-template-project/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

The caller needs a complete record. An oversized second field must never expose a partially written first field. Keeping the buffer local lets the return type distinguish a finished record from failure.

## I. Basic usage and scenarios

Start with `Field`. Check the length before unsigned subtraction, then choose padding placement using the alignment policy. Combine field types in `Report`, encode the count in the input type and fold addition over the widths. A logical AND fold writes in order and stops on the first failure.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

enum class Align { left, right };

template<std::size_t Width, Align Side = Align::left, char Pad = ' '>
struct Field {
    static_assert(Width <= 200);
    static constexpr std::size_t width = Width;

    static bool write(std::string& out, std::string_view text) {
        if (text.size() > Width) return false;
        auto gap = Width - text.size();
        if constexpr (Side == Align::right) out.append(gap, Pad);
        out.append(text);
        if constexpr (Side == Align::left) out.append(gap, Pad);
        return true;
    }
};

template<class... Fields>
struct Report {
    static_assert(sizeof...(Fields) <= 32);
    using Input = std::array<std::string_view, sizeof...(Fields)>;
    static constexpr std::size_t width = (std::size_t{0} + ... + Fields::width);

    static std::optional<std::string> format(const Input& cells) {
        std::string row;
        row.reserve(width);
        std::size_t i = 0;
        if (!(Fields::write(row, cells[i++]) && ...)) return std::nullopt;
        return row;
    }
};

bool run_case() {
    using Line = Report<Field<4>, Field<3, Align::right, '0'>, Field<2>>;
    static_assert(Line::width == 9);
    auto a = Line::format({"A", "7", "ok"});
    auto b = Line::format({"BETA", "123", ""});
    auto bad = Line::format({"A", "1234", "x"});
    auto zero = Report<Field<0>>::format({""});
    return a && *a == "A   007ok" && b && *b == "BETA123  "
        && !bad && zero && zero->empty() && !Report<Field<0>>::format({"x"});
}

int main() { return !run_case(); }
```

**Trace the result**

The first row consists of `"A   "`, `"007"` and `"ok"` for a total width of 9. The second checks exact fits and empty text. The third needs four positions in the second field and yields a disengaged `optional`. A successful zero-width field still returns an engaged result containing an empty string.

## II. Real-world case - MSVC STL `<ranges>`

[ranges · L7091-L7097](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/ranges#L7091-L7097) (abridged, with internal macros and names from the repository snapshot).

```cpp
    template <class _CallbackType>
    constexpr auto _Tuple_for_each_closure(_CallbackType& _Callback) noexcept {
        return [&_Callback]<class... _ViewTupleTypes>(_ViewTupleTypes&&... _View_tuples) noexcept(
                   noexcept(((void) (_STD invoke(_Callback, _STD forward<_ViewTupleTypes>(_View_tuples))), ...))) {
            ((void) (_STD invoke(_Callback, _STD forward<_ViewTupleTypes>(_View_tuples))), ...);
        };
    }
```

The library helper uses a comma fold to invoke callbacks in order. Our built-in logical AND fold also runs left to right and stops on failure. Try counting calls to the third field when the second is too long.

## III. Caveats

Widths count `char` units. The examples use ASCII and do not compute Unicode display width. Each `string_view` borrows its input only during formatting. The input array has fixed length, but omitted aggregate initializers produce empty views. A required field could add a nonempty check.

## IV. Practice

- 0 - [Validate lengths before computing padding, fold the widths and writes, and reject the entire row on overflow.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/17-template-project/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/17-template-project/0.cpp`

```bash
d2x checker templates-17-template-project-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Revisit [type lists](./11-typelist.md), [policies](./13-policy-based-design.md) and [offsets](./16-compile-time-computation.md). As an extension, return the first oversized field index and test failures at both ends.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
