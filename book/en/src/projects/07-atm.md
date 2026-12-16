<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/07-atm.html
[English]: ./07-atm.html

# Build an ATM state machine with requests, replies and cancellation

Chapter 4 and Appendix C of Anthony Williams's *C++ Concurrency in Action* use an ATM to explain messaging. This independent exercise reuses the [typed channel](./06-messaging.md), dispatches events with C++17 `variant` and pairs each request with a C++11 `promise/future` reply.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/promise) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/07-atm.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/07-atm/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

The bank can decline an enqueued withdrawal. The terminal owns the session state. One bank thread owns the balance and combines validation and debit into a single processing step. A one-shot reply gives the terminal the decision for this request.

## I. Basic usage and scenarios

**From input to reply.** The test script posts input events. The main thread runs the terminal and a bank thread handles verification or withdrawal. Take the future before moving the promise into the bank channel. Return offline on rejection and wait for a reply only after successful enqueue.

| Current state | Input and outcome | Next state |
|---|---|---|
| Idle | Insert card | Await PIN |
| Await PIN | Verified | Ready |
| Await PIN | Wrong PIN or offline | Idle |
| Ready | Invalid amount or insufficient funds | Ready |
| Ready | Paid or offline | Idle |
| Any active state | Cancel | Idle |

Other combinations return `invalid` and preserve the state. Predict the replies from this table before reading the `accept` overloads. The channel from the previous project is included so this page runs independently.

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

struct Card {};
struct Pin { int digits; };
struct Withdraw { int amount; };
struct Cancel {};
using Input = std::variant<Card, Pin, Withdraw, Cancel>;
using Operation = std::variant<Pin, Withdraw>;
enum class Reply { invalid, enter_pin, ready, wrong_pin, paid, refused, cancelled, offline };

struct Request {
    Operation action;
    std::promise<Reply> reply;
};
using Bank = Channel<Request>;

int serve(Bank& inbox) {
    int balance = 50;
    while (auto request = inbox.receive()) {
        Reply result;
        if (auto pin = std::get_if<Pin>(&request->action)) {
            result = pin->digits == 1234 ? Reply::ready : Reply::wrong_pin;
        } else {
            int n = std::get<Withdraw>(request->action).amount;
            if (n > 0 && n <= balance) {
                balance -= n;
                result = Reply::paid;
            } else {
                result = Reply::refused;
            }
        }
        request->reply.set_value(result);
    }
    return balance;
}

class Atm {
    enum class State { idle, pin, ready };
    State state = State::idle;
    Bank& bank;

    Reply ask(Operation op) {
        Request request{op, {}};
        auto answer = request.reply.get_future();
        if (!bank.send(std::move(request))) return Reply::offline;
        return answer.get();
    }
    Reply accept(Card) {
        if (state != State::idle) return Reply::invalid;
        state = State::pin;
        return Reply::enter_pin;
    }
    Reply accept(Pin pin) {
        if (state != State::pin) return Reply::invalid;
        auto reply = ask(pin);
        state = reply == Reply::ready ? State::ready : State::idle;
        return reply;
    }
    Reply accept(Withdraw w) {
        if (state != State::ready) return Reply::invalid;
        auto reply = ask(w);
        if (reply != Reply::refused) state = State::idle;
        return reply;
    }
    Reply accept(Cancel) {
        if (state == State::idle) return Reply::invalid;
        state = State::idle;
        return Reply::cancelled;
    }
public:
    explicit Atm(Bank& b) : bank(b) {}
    Reply handle(Input event) {
        return std::visit([this](auto e) { return accept(e); }, event);
    }
};

bool run_case() {
    Channel<Input> keys;
    for (Input event : std::vector<Input>{
             Withdraw{1}, Card{}, Pin{0}, Withdraw{1},
             Card{}, Pin{1234}, Cancel{}, Withdraw{1},
             Card{}, Pin{1234}, Withdraw{-1}, Withdraw{60}, Withdraw{20},
             Withdraw{1}, Card{}, Pin{1234}, Withdraw{30}}) {
        if (!keys.send(event)) return false;
    }
    keys.close();

    Bank bank;
    Atm atm(bank);
    auto worker = std::async(std::launch::async, [&] { return serve(bank); });
    std::vector<Reply> log;
    try {
        while (auto event = keys.receive()) log.push_back(atm.handle(*event));
    } catch (...) {
        bank.close();
        throw;
    }
    bank.close();
    int balance = worker.get();
    using R = Reply;
    return log == std::vector<R>{
               R::invalid, R::enter_pin, R::wrong_pin, R::invalid,
               R::enter_pin, R::ready, R::cancelled, R::invalid,
               R::enter_pin, R::ready, R::refused, R::refused, R::paid,
               R::invalid, R::enter_pin, R::ready, R::paid}
        && balance == 0 && !keys.send(Card{})
        && atm.handle(Card{}) == R::enter_pin && atm.handle(Pin{1234}) == R::offline;
}

int main() { return !run_case(); }
```

**Trace the result**

Start with 50. Withdrawals before verification, after a wrong PIN and after cancellation are invalid. After verification, a negative amount and 60 are refused. Withdrawing 20 succeeds and ends the session. A fresh session takes exactly the remaining 30. Drain input before closing the bank and join to observe zero. One final verification exercises the offline path.

## II. Real-world case - MSVC STL `<future>`

[future · L1081-L1087](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future#L1081-L1087) (abridged, with internal macros and names from the repository snapshot).

```cpp
    _NODISCARD_GET_FUTURE future<_Ty> get_future() {
        return future<_Ty>(_From_raw_state_tag{}, _MyPromise._Get_state_for_future());
    }

    void set_value(const _Ty& _Val) {
        _MyPromise._Get_state_for_set()._Set_value(_Val, false);
    }
```

`get_future` and `set_value` refer to the same shared state. The promise travels in the request while the terminal retains the matching future. Each reply reaches its own waiter.

## III. Caveats

This single-account simulation uses a fixed PIN and local session to illustrate transitions. The bank trusts its only terminal. `paid` denotes a simulated debit. One request can be outstanding and cancellation cannot interrupt the wait. Timeouts, persistence, duplicate suppression and compensation for dispenser failure are outside this model.

## IV. Practice

- 0 - [Implement amount validation, reply delivery, authentication transitions, withdrawal checks and cancellation.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/07-atm/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/07-atm/0.cpp`

```bash
d2x checker projects-07-atm-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review [promise and future](../cpp11/40-promise-future.md). Turn replies into events with a waiting state and correlation IDs. Test that a late verification after cancellation cannot unlock a new session.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
