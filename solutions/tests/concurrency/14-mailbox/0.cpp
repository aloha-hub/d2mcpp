// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/14-mailbox/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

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

int main() {
    d2x::check(run_case(), "receive while open, drain before Stop and reject late sends");
    return 0;
}
