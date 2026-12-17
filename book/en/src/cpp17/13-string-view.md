<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp17/13-string-view.html
[English]: ./13-string-view.html

# Borrowed strings with string_view

C++17 string_view can borrow a key from a configuration line. Delayed processing changes the lifetime requirements.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/string/basic_string_view) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/13-string-view.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/13-string-view/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A view accepts a literal or a buffer slice without allocating. The caller keeps its storage valid.

## I. Basic usage and scenarios

The delimiter position is the key length. npos as a count takes the remaining characters. Explicitly construct a string to keep a copy.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <string>
#include <string_view>

std::string_view key(std::string_view line) {
    return line.substr(0, line.find('='));
}

bool run_case() {
    std::string row = "mode=fast";
    auto view = key(row);
    std::string saved(view);
    row.front() = 'M';
    return view == "Mode" && saved == "mode"
        && key("bare") == "bare" && key("=v").empty()
        && key(std::string_view("a\0b=x", 5)).size() == 3;
}

int main() { return !run_case(); }
```

**Trace the result**

Changing the first character through front changes the view alone. The explicit length preserves the embedded zero.

## II. Real-world case - MSVC STL `<__msvc_string_view.hpp>`

[__msvc_string_view.hpp · L1694-L1699](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/__msvc_string_view.hpp#L1694-L1699) (abridged, with internal macros and names from the repository snapshot).

```cpp
    _NODISCARD constexpr basic_string_view substr(const size_type _Off = 0, size_type _Count = npos) const {
        // return a new basic_string_view moved forward by _Off and trimmed to _Count elements
        _Check_offset(_Off);
        _Count = _Clamp_suffix_size(_Off, _Count);
        return basic_string_view(_Mydata + _Off, _Count);
    }
```

substr on a view combines an offset and length. substr on a string produces an owning string.

## III. Caveats

Assigning the result of string::substr directly to a view borrows a temporary. Slice a view of the original and keep it valid. data need not be terminated at the slice boundary.

## Advanced lab · Parsing a port from a bounded view

The first column of `8080,443` ends at a comma. Accept decimal digits with optional leading zeros and a port in [1,65535]. Whitespace is significant.

| Input | Conversion | Extra check |
| --- | --- | --- |
| First four bytes | Stops exactly at the end | Validate the port |
| Entire record | Converts a prefix | Reject the remaining comma |
| 65536 | Fits typical unsigned types | Reject outside the range |
| Very long number | May exceed the numeric type | Inspect ec first |

Handle the empty view before computing the end pointer. Check both members of the conversion result.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <charconv>
#include <string_view>
#include <optional>
#include <system_error>

std::optional<unsigned> parse_port(std::string_view text) {
    if (text.empty()) return std::nullopt;
    unsigned port = 0;
    const char* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, port);
    if (result.ec != std::errc{} || result.ptr != end)
        return std::nullopt;
    if (port == 0 || port > 65535) return std::nullopt;
    return port;
}

bool run_case() {
    std::string_view record = "8080,443";
    return parse_port(record.substr(0, 4)) == 8080
        && parse_port("1") == 1 && parse_port("65535") == 65535
        && !parse_port(record) && !parse_port(" 80")
        && !parse_port("0") && !parse_port("65536")
        && !parse_port("999999999999999999999999999999")
        && !parse_port(std::string_view("8\0x", 3))
        && !parse_port({});
}

int main() { return !run_case(); }
```

**Diagnosis**　Dropping the pointer check accepts a numeric prefix and an embedded zero. Passing an explicit length of three preserves that byte. The returned optional owns its number. Use a variant if callers need different error categories.

## IV. Practice

- 0 - [Return a slice and preserve an independent copy before the edit.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/13-string-view/0.cpp)
- 1 - [Respect the view boundary and reject trailing bytes, empty input, overflow and invalid ports.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp17/tests/13-string-view/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/cpp17/tests/13-string-view/0.cpp`

```bash
d2x checker cpp17-13-string-view-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Check lifetimes before sending views to an [asynchronous mailbox](../concurrency/14-mailbox.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
