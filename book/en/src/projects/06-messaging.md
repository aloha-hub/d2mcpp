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

## Advanced lab · Drain or cancel while preserving unsent messages

Reduce the channel to one slot so a sender must also wait when it is full. Normal closure leaves the last packet available to a receiver. Cancellation discards the packet still in the slot. The first stop request wins, so a later call cannot reverse a promise already made to a receiver.

### When does the sender give up ownership?

`send(Packet&)` borrows a nonempty unique pointer. The caller must avoid concurrent access to it during the call. A sender moves the pointer only after checking under lock that the slot is open and empty. On rejection the caller can send the same packet elsewhere. Cancellation leaves a packet already taken by a receiver alone.

| State | Sender | Receiver |
|---|---|---|
| Open and empty | Install packet | Wait |
| Open and full | Wait | Take packet |
| Closed normally | Keep argument and return failure | Take any last packet, then report drained |
| Cancelled | Keep argument and return failure | Report cancelled |

Cancellation moves the pending packet to a local variable for destruction outside the lock. Both kinds of waiter share a condition variable, so broadcast on each change and let every thread recheck its own condition.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <future>
#include <memory>
#include <mutex>
#include <utility>
#include <variant>

enum class Stop { drained, cancelled };
using Packet = std::unique_ptr<int>;
using Result = std::variant<Packet, Stop>;

class Slot {
    enum class State { open, closed, cancelled };
    State state = State::open;
    std::mutex mutex;
    std::condition_variable changed;
    Packet pending;
public:
    bool send(Packet& p) {
        if (!p) return false;
        std::unique_lock lock(mutex);
        changed.wait(lock, [&] { return !pending || state != State::open; });
        if (state != State::open) return false;
        pending = std::move(p);
        lock.unlock();
        changed.notify_all();
        return true;
    }

    Result receive() {
        std::unique_lock lock(mutex);
        changed.wait(lock, [&] { return pending || state != State::open; });
        if (!pending)
            return state == State::cancelled ? Stop::cancelled : Stop::drained;
        auto p = std::move(pending);
        lock.unlock();
        changed.notify_all();
        return Result{std::move(p)};
    }

    void stop(Stop how) {
        Packet discard;
        {
            std::lock_guard lock(mutex);
            if (state != State::open) return;  // first stop wins
            if (how == Stop::cancelled) {
                state = State::cancelled;
                discard = std::move(pending);
            } else {
                state = State::closed;
            }
        }
        changed.notify_all();
    }
};

bool run_case() {
    Slot normal;
    auto a = std::make_unique<int>(1);
    if (!normal.send(a) || a) return false;
    normal.stop(Stop::drained);
    normal.stop(Stop::cancelled);
    auto value = std::get<Packet>(normal.receive());
    if (!value || *value != 1 || std::get<Stop>(normal.receive()) != Stop::drained)
        return false;

    Slot full;
    auto b = std::make_unique<int>(2), c = std::make_unique<int>(3);
    if (!full.send(b) || b) return false;
    auto sender = std::async(std::launch::async, [&] { return full.send(c); });
    full.stop(Stop::cancelled);
    if (sender.get() || !c || *c != 3) return false;
    if (std::get<Stop>(full.receive()) != Stop::cancelled) return false;

    Slot empty;
    auto receiver = std::async(std::launch::async, [&] { return empty.receive(); });
    empty.stop(Stop::cancelled);
    empty.stop(Stop::drained);
    return std::get<Stop>(receiver.get()) == Stop::cancelled
        && !empty.send(c) && c && *c == 3;
}

int main() { return !run_case(); }
```

**Allow both schedules.** The full slot already holds 2 and has no receiver. Sending 3 therefore cannot succeed. The sender might wait and be awakened, or first check the predicate after cancellation. Both paths must preserve 3. The main thread waits for `sender.get()` before inspecting the pointer to avoid concurrent access.

The final case leaves the slot empty for a receiver. The test asserts observable outcomes without assuming that another thread has already blocked. Remove the stop condition from either predicate on paper and trace why even a broadcast would leave that waiter unable to pass its next check.

## IV. Practice

- 0 - [Move payloads, wait for data or closure, detect drainage, broadcast and forward to the visitor.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/06-messaging/0.cpp)
- 1 - [Let both wait predicates observe shutdown, transfer ownership only on success and discard pending data on cancellation.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/06-messaging/1.cpp)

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
