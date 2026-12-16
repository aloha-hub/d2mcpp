// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/07-atm/0.cpp
// Exercise/练习: projects | 07-atm | Build an ATM state machine with requests, replies and cancellation
// Tips/提示: Implement amount validation, reply delivery, authentication transitions, withdrawal checks and cancellation.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/promise
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/07-atm.md
// Auto-Checker/自动检测命令: d2x checker projects-07-atm-0

// 1. Implement amount validation, reply delivery, authentication transitions, withdrawal checks and cancellation.
import std;
import d2x;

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
            if (D2X_YOUR_ANSWER) {
                balance -= n;
                result = Reply::paid;
            } else {
                result = Reply::refused;
            }
        }
        D2X_YOUR_ANSWER;
    }
    return balance;
}

class Atm {
    enum class State { idle, pin, ready };
    State state = State::idle;
    Bank& bank;

    Reply ask(Operation op) {
        Request request{op, {}};
        auto answer = D2X_YOUR_ANSWER;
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
        state = D2X_YOUR_ANSWER;
        return reply;
    }
    Reply accept(Withdraw w) {
        if (D2X_YOUR_ANSWER) return Reply::invalid;
        auto reply = ask(w);
        if (reply != Reply::refused) state = State::idle;
        return reply;
    }
    Reply accept(Cancel) {
        if (state == State::idle) return Reply::invalid;
        state = D2X_YOUR_ANSWER;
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

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
