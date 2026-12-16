<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/14-mailbox.html
[English]: ./14-mailbox.html

# A single-consumer mailbox and state machine

Chapter 4 and Appendix C motivate a smaller ATM protocol. C++17 variant encodes three commands. One consumer owns the balance.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/14-mailbox.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/14-mailbox/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Querying and later debiting splits a decision. Send a debit request and decide locally instead.

## I. Basic usage and scenarios

Enqueue Stop and mark closure in the same critical section. Copy and remove the front under lock, then process outside. Assume one consumer, small positive amounts and representable totals.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <future>
#include <mutex>
#include <queue>
#include <variant>

struct Credit { int n; };
struct Debit { int n; };
struct Stop {};
using Message = std::variant<Credit, Debit, Stop>;

class Mailbox {
    std::mutex m;
    std::condition_variable cv;
    std::queue<Message> messages;
    bool closed = false;

    bool ready_locked() const { return !messages.empty(); }
public:
    bool pending() {
        std::lock_guard<std::mutex> lock(m);
        return ready_locked();
    }

    bool send(Message msg) {
        {
            std::lock_guard<std::mutex> lock(m);
            if (closed) return false;
            messages.push(msg);
            closed = std::holds_alternative<Stop>(msg);
        }
        cv.notify_one();
        return true;
    }

    Message receive() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [&] { return ready_locked(); });
        auto next = messages.front();
        messages.pop();
        return next;
    }
};

int process(Mailbox& box) {
    int balance = 0;
    for (;;) {
        auto msg = box.receive();
        if (auto p = std::get_if<Credit>(&msg)) balance += p->n;
        else if (auto q = std::get_if<Debit>(&msg)) {
            if (balance >= q->n) balance -= q->n;
        } else return balance;
    }
}

bool run_case() {
    Mailbox box;
    if (box.pending() || !box.send(Credit{8}) || !box.pending()) return false;
    if (!std::holds_alternative<Credit>(box.receive()) || box.pending())
        return false;
    box.send(Credit{8});
    box.send(Debit{10});
    box.send(Debit{3});
    box.send(Stop{});
    auto result = std::async(std::launch::async, [&] { return process(box); });
    return !box.send(Credit{1}) && result.get() == 5 && !box.pending();
}

int main() { return !run_case(); }
```

**Check**　First probe empty, open with work, and empty after receive before starting the worker. The wait and snapshot share the predicate. A snapshot cannot reserve an item for another call.

**Trace the result**

All sends precede startup to exercise early notifications. The balance goes from eight to eight to five. Stop follows accepted work and later sends fail.

## II. Real-world case - MSVC STL `<queue>`

[queue · L119-L125](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/queue#L119-L125) (abridged, with internal macros and names from the repository snapshot).

```cpp
    void push(const value_type& _Val) {
        c.push_back(_Val);
    }

    void push(value_type&& _Val) {
        c.push_back(_STD move(_Val));
    }
```

Queue forwards to the underlying container. Protect front, copy and pop together as one receive operation.

## III. Caveats

One Stop terminates one consumer. This unbounded example assumes successful stop delivery. Address allocation failure, shutdown, signed amounts and overflow before reuse. See [bounded queues](./05-lock-based-queue.md).

## IV. Practice

- 0 - [Recognize the stop message and wait for a nonempty queue.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/14-mailbox/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/14-mailbox/0.cpp`

```bash
d2x checker concurrency-14-mailbox-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Compare [variant visitation](../cpp17/16-variant.md). Add a reply channel to distinguish enqueue success from a successful debit.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
