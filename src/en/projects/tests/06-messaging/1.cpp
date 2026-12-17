// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/06-messaging/1.cpp
// Exercise/练习: projects | 06-messaging | Drain or cancel while preserving unsent messages
// Tips/提示: Let both wait predicates observe shutdown, transfer ownership only on success and discard pending data on cancellation.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/condition_variable/notify_all
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/06-messaging.md
// Auto-Checker/自动检测命令: d2x checker projects-06-messaging-1

// 1. Let both wait predicates observe shutdown, transfer ownership only on success and discard pending data on cancellation.
import std;
import d2x;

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
        changed.wait(lock, [&] { return D2X_YOUR_ANSWER; });
        if (state != State::open) return false;
        pending = D2X_YOUR_ANSWER;
        lock.unlock();
        changed.notify_all();
        return true;
    }

    Result receive() {
        std::unique_lock lock(mutex);
        changed.wait(lock, [&] { return D2X_YOUR_ANSWER; });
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
                discard = D2X_YOUR_ANSWER;
            } else {
                state = State::closed;
            }
        }
        D2X_YOUR_ANSWER;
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

int main() {
    d2x::check(run_case(), "stop policy must unblock both sides and retain rejected packets");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
