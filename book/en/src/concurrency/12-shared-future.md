<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/12-shared-future.html
[English]: ./12-shared-future.html

# One publication and multiple readers with shared_future

C++11 shared_future supports copying a handle and retrieving a result repeatedly. See Chapter 4 and Item 39.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/shared_future) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/12-shared-future.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/12-shared-future/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Late readers should observe the same publication. The state can hold an exception too.

## I. Basic usage and scenarios

Obtain one future and call share. The original becomes invalid. Capture a separate handle by value.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <future>
#include <stdexcept>

bool run_case() {
    std::promise<int> source;
    auto once = source.get_future();
    auto shared = once.share();
    auto read = [shared] { return shared.get() + 1; };
    auto worker = std::async(std::launch::async, read);
    source.set_value(20);
    int first = shared.get();
    int second = shared.get();
    return !once.valid() && shared.valid() && first == 20
        && second == 20 && worker.get() == 21;
}

int main() { return !run_case(); }
```

**Trace the result**

The caller gets twenty twice and the worker gets twenty-one. A stored exception rethrows on each get. Waiting alone does not retrieve it.

## II. Real-world case - MSVC STL `<future>`

[future · L934-L937](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future#L934-L937) (abridged, with internal macros and names from the repository snapshot).

```cpp
    const _Ty& get() const {
        // block until ready then return the stored result or throw the stored exception
        return this->_Get_value();
    }
```

For an object get returns a const reference. Copy before the last owner of the shared state disappears.

## III. Caveats

Publishing after worker.get would create a cycle. The shared state does not protect mutable objects reached through the result.

## IV. Practice

- 0 - [Convert the unique handle and fulfill the promise, checking repeated retrieval.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/12-shared-future/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/12-shared-future/0.cpp`

```bash
d2x checker concurrency-12-shared-future-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

For repeated messages use a [queue](./05-lock-based-queue.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
