<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/11-call-once.html
[English]: ./11-call-once.html

# One successful initialization with call_once

C++11 call_once supports shared setup and retry after failure. See concurrency Chapter 3.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/call_once) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/11-call-once.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/11-call-once/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Claiming a flag before loading gives readers no completion or exception protocol.

## I. Basic usage and scenarios

Keep the flag beside the data. Fail synchronously once, then let either caller initialize it.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <future>
#include <stdexcept>

class Settings {
    std::once_flag once;
    int attempts = 0;
    int port = 0;
public:
    int read() {
        std::call_once(once, [this] {
            if (++attempts == 1) throw std::runtime_error("retry");
            port = 8080;
        });
        return port;
    }
    int tries_after_join() const { return attempts; }
};

bool run_case() {
    Settings s;
    try { s.read(); return false; }
    catch (const std::runtime_error&) {}
    auto a = std::async(std::launch::async, [&] { return s.read(); });
    int b = s.read();
    return a.get() == 8080 && b == 8080 && s.tries_after_join() == 2;
}

int main() { return !run_case(); }
```

**Trace the result**

Active calls on the flag are ordered. A successful call synchronizes with passive returns, publishing port. Read attempts only after both readers finish.

## II. Real-world case - MSVC STL `<xcall_once.h>`

[xcall_once.h · L101-L105](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xcall_once.h#L101-L105) (abridged, with internal macros and names from the repository snapshot).

```cpp
    if (_Pending != 0) {
        _Init_once_completer _Op{_Once, _Init_once_init_failed};
        _STD invoke(_STD forward<_Fn>(_Fx), _STD forward<_Args>(_Ax)...);
        _Op._DwFlags = 0;
    }
```

The internal guard starts with a failure marker. Only normal completion clears it.

## III. Caveats

Prior side effects survive failure. Construct a local result before committing it. Avoid recursive use of the same flag.

## IV. Practice

- 0 - [Serialize initialization and verify two attempts and two successful reads.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/11-call-once/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/11-call-once/0.cpp`

```bash
d2x checker concurrency-11-call-once-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Local static initialization is also thread safe since C++11. For reloads see [snapshots](../cpp14/10-shared-lock.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
