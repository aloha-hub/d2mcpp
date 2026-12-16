# Shared data, locks, and invariants

[中文](../../concurrency/02-shared-data.html)

> [Concurrency module](./00-overview.md) · Book chapter 3 · Example minimum C++11; course exercises use C++23.

Book chapter 3: protect invariants, not just individual fields. Two atomic balances do not make a transfer transactional. Acquire both account locks with `std::lock`, and let unique_lock release them. C++17 scoped_lock simplifies this pattern.

Reject the same account before trying to lock the same non-recursive mutex twice. Amounts are positive and small enough to avoid overflow in this example; production arithmetic needs range checks. All concurrent balance access must follow this protocol; direct inspection here occurs after join. Encapsulate fields in a real interface and avoid arbitrary callbacks while holding locks.

Shared mutexes are not automatically faster or fair. Const member functions still need synchronization when updating caches. Use call_once or function-local static initialization for one-time setup.

## Runnable example

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <thread>

struct Account {
    std::mutex mutex;
    int balance;
    explicit Account(int value) : balance(value) {}
};

bool transfer(Account& from, Account& to, int amount) {
    if (&from == &to || amount <= 0) return false;
    std::unique_lock<std::mutex> a(from.mutex, std::defer_lock);
    std::unique_lock<std::mutex> b(to.mutex, std::defer_lock);
    std::lock(a, b);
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

int main() { return !run_case(); }
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/02-shared-data/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 02-shared-data
d2x checker concurrency-02-shared-data-0
mcpp test -p solutions concurrency/02-shared-data
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
