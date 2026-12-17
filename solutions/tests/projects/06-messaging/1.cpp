// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/projects/tests/06-messaging/1.cpp
// CI and maintainers only. Start with the exercise above.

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

int main() {
    d2x::check(run_case(), "stop policy must unblock both sides and retain rejected packets");
    return 0;
}
