<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/06-messaging.html
[English]: ./06-messaging.html

# Build a typed messaging framework with close and drain

Extend the [single-consumer mailbox](../concurrency/14-mailbox.md) with C++11 condition variables and C++17 `optional` and `variant`. A reusable `Channel<T>` keeps closure separate from business commands. The next project uses the same channel for bank requests.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/06-messaging.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/06-messaging/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A queued `Stop` reaches only one consumer. With several consumers, who counts how many stop messages to send? A persistent closed flag lets even late receivers decide when to leave.

## I. Basic usage and scenarios

**Specify receive first.**

| Channel | Empty queue | Pending messages |
|---|---|---|
| Open | Wait | Take the front |
| Closed | Return no value | Keep taking the front |

**Choose the protocol.** `Channel<Command>` accepts `Add` and `Reset`. After unlocking, `std::visit` selects a handler. Moving the variant delivers unique ownership to the by-value handler. `Channel<int>` reuses the same shutdown logic without reserving a sentinel value.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <future>
#include <mutex>
#include <optional>
#include <queue>
#include <type_traits>
#include <utility>
#include <variant>
#include <memory>
#include <vector>

template<class T>
class Channel {
    static_assert(std::is_nothrow_move_constructible_v<T>);
    std::mutex mutex;
    std::condition_variable available;
    std::queue<T> queue;
    bool closed = false;
public:
    bool send(T message) {
        {
            std::lock_guard lock(mutex);
            if (closed) return false;
            queue.push(std::move(message));
        }
        available.notify_one();
        return true;
    }
    std::optional<T> receive() {
        std::unique_lock lock(mutex);
        available.wait(lock, [&] { return closed || !queue.empty(); });
        if (queue.empty()) return std::nullopt;
        std::optional<T> next(std::in_place, std::move(queue.front()));
        queue.pop();
        return next;
    }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        available.notify_all();
    }
};

struct Add { std::unique_ptr<int> value; };
struct Reset {};
using Command = std::variant<Add, Reset>;

struct Counter {
    int n = 0;
    void operator()(Add add) { n += *add.value; }
    void operator()(Reset) { n = 0; }
};

bool run_case() {
    Channel<Command> inbox;
    Counter counter;
    std::vector<int> trace;
    auto post = [&](int n) { return inbox.send(Add{std::make_unique<int>(n)}); };
    if (!post(4) || !inbox.send(Reset{}) || !post(7)) return false;
    inbox.close();
    inbox.close();
    if (post(20)) return false;
    while (auto next = inbox.receive()) {
        std::visit(counter, std::move(*next));
        trace.push_back(counter.n);
    }
    if (trace != std::vector<int>{4, 0, 7} || inbox.receive()) return false;

    Channel<int> numbers;
    auto take = [&] { return numbers.receive(); };
    auto first = std::async(std::launch::async, take);
    std::future<std::optional<int>> second;
    try {
        second = std::async(std::launch::async, take);
        numbers.send(42);
    } catch (...) {
        numbers.close();
        throw;
    }
    numbers.close();
    auto a = first.get();
    auto b = second.get();
    return (a == 42 && !b) || (b == 42 && !a);
}

int main() { return !run_case(); }
```

**Trace the result**

Queue three commands and close before receiving. The trace still reads 4, 0, 7. A fourth send fails and repeated receives after draining return no value. In the second test either receiver can get 42. The other must finish with no value.

## II. Real-world case - MSVC STL `<mutex>`

[mutex · L540-L545](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/mutex#L540-L545) (abridged, with internal macros and names from the repository snapshot).

```cpp
    template <class _Predicate>
    void wait(unique_lock<mutex>& _Lck, _Predicate _Pred) { // wait for signal and test predicate
        while (!_Pred()) {
            wait(_Lck);
        }
    }
```

The predicate overload of `wait` loops until its condition holds. Notifications can precede waiting and wakeups can be spurious. The queue and the closed flag record state under the same lock.

## III. Caveats

By-value send may consume the argument even on rejection. Moves must be nonthrowing. Moves and destructors must avoid reentering the channel under its lock. Removal order does not guarantee completion order with multiple receivers. This queue is unbounded. Close and wait for every user before destruction.

## IV. Practice

- 0 - [Move payloads, wait for data or closure, detect drainage, broadcast and forward to the visitor.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/06-messaging/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/06-messaging/0.cpp`

```bash
d2x checker projects-06-messaging-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Appendix C of Anthony Williams's *C++ Concurrency in Action* develops message passing around an ATM example. We simplify dispatch with a closed set of C++17 alternatives. Add a dedicated reply path for each request in the [next project](./07-atm.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
