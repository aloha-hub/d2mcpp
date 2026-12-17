// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/07-atm/1.cpp
// Exercise/练习: projects | 07-atm | How do you retry after losing a reply?
// Tips/提示: Deduplicate by terminal and request number, detect amount conflicts and replay receipts without debiting twice.
// Docs/文档: https://en.cppreference.com/w/cpp/container/map/emplace
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/07-atm.md
// Auto-Checker/自动检测命令: d2x checker projects-07-atm-1

// 1. Deduplicate by terminal and request number, detect amount conflicts and replay receipts without debiting twice.
import std;
import d2x;

enum class Decision { paid, refused, conflict };
struct Receipt {
    Decision decision;
    std::optional<int> balance_after;
};
struct Withdrawal { int terminal, number, amount; };

class Ledger {
    using Key = std::pair<int, int>;
    struct Record { int amount; Receipt receipt; };
    std::map<Key, Record> history;
    int balance = 50;
public:
    Receipt process(Withdrawal w) {
        Key id{D2X_YOUR_ANSWER};
        auto found = history.find(id);
        if (found != history.end()) {
            const auto& past = found->second;
            if (D2X_YOUR_ANSWER)
                return {Decision::conflict, std::nullopt};
            return D2X_YOUR_ANSWER;
        }

        bool ok = w.amount > 0 && w.amount <= balance;
        int next = ok ? balance - w.amount : balance;
        Receipt answer{ok ? Decision::paid : Decision::refused, next};
        history.emplace(id, Record{w.amount, answer});  // may allocate
        D2X_YOUR_ANSWER;  // commit only after recording the decision
        return answer;
    }
    int current() const { return balance; }
    std::size_t records() const { return history.size(); }
};

bool run_case() {
    Ledger bank;
    auto send = [&](Withdrawal w) {
        std::promise<Receipt> reply;  // fresh on every attempt
        auto result = reply.get_future();
        reply.set_value(bank.process(w));
        return result;
    };
    auto expect = [&](Withdrawal w, Decision d, std::optional<int> after) {
        auto receipt = send(w).get();
        return receipt.decision == d && receipt.balance_after == after;
    };
    using D = Decision;
    (void)send({1, 7, 20});  // discard the first reply
    if (bank.current() != 30 || bank.records() != 1) return false;
    if (!expect({1, 8, 40}, D::refused, 30)) return false;
    if (!expect({2, 7, 10}, D::paid, 20)) return false;
    if (!expect({1, 7, 25}, D::conflict, std::nullopt)) return false;
    if (!expect({1, 7, 20}, D::paid, 30)) return false;
    if (!expect({1, 8, 40}, D::refused, 30)) return false;
    if (bank.current() != 20 || bank.records() != 3) return false;
    if (!expect({1, 9, -1}, D::refused, 20)) return false;
    if (!expect({1, 10, 20}, D::paid, 0)) return false;
    return expect({1, 10, 20}, D::paid, 0)
        && bank.current() == 0 && bank.records() == 5;
}

int main() {
    d2x::check(run_case(), "a retry must replay the same receipt without changing current funds");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
