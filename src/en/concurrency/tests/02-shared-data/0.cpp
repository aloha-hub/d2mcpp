// d2mcpp | concurrency | 02-shared-data | Shared data, locks, and invariants
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/02-shared-data.md
// Check: d2x checker concurrency-02-shared-data-0
// Book: C++ Concurrency in Action, Second Edition, chapter 3.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

struct Account {
    std::mutex mutex;
    int balance;
    explicit Account(int value) : balance(value) {}
};

bool transfer(Account& from, Account& to, int amount) {
    if (&from == &to || amount <= 0) return false;
    std::unique_lock<std::mutex> a(from.mutex, std::defer_lock);
    std::unique_lock<std::mutex> b(to.mutex, std::defer_lock);
    D2X_YOUR_ANSWER;
    if (from.balance < amount) return false;
    from.balance -= amount;
    to.balance += amount;
    return true;
}

bool run_case() {
    Account a(1000), b(1000);
    std::thread worker([&] {
        for (int i = 0; i < 500; ++i) transfer(a, b, 1);
    });
    for (int i = 0; i < 500; ++i) transfer(b, a, 1);
    worker.join();
    return a.balance == 1000 && b.balance == 1000 &&
           !transfer(a, a, 1) && !transfer(a, b, 1001) &&
           a.balance + b.balance == 2000;
}

int main() {
    d2x::check(run_case(), "Shared data, locks, and invariants");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
