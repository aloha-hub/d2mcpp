// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/13-cas-budget/1.cpp
// Exercise/练习: concurrency | 13-cas-budget | Reserve worker slots and memory pages in one CAS
// Tips/提示: Decode and check both balances, then distinguish a stale snapshot from insufficient quota.
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/13-cas-budget.md
// Auto-Checker/自动检测命令: d2x checker concurrency-13-cas-budget-1

// 1. Decode and check both balances, then distinguish a stale snapshot from insufficient quota.
import std;
import d2x;

unsigned quotas(unsigned slots, unsigned pages) {
    return (slots << 8) | pages;
}

enum class Result { granted, denied, retry };

Result attempt(std::atomic<unsigned>& balance, unsigned& seen,
               unsigned slots, unsigned pages) {
    const unsigned free_slots = D2X_YOUR_ANSWER;
    const unsigned free_pages = D2X_YOUR_ANSWER;
    if (!slots || !pages || D2X_YOUR_ANSWER)
        return Result::denied;
    const unsigned target = D2X_YOUR_ANSWER;
    if (balance.compare_exchange_strong(seen, target, std::memory_order_relaxed))
        return Result::granted;
    return D2X_YOUR_ANSWER;
}

bool run_case() {
    using R = Result;
    std::atomic<unsigned> balance{quotas(5, 9)};
    unsigned a = balance.load(), b = a, c = a;
    if (attempt(balance, a, 2, 4) != R::granted ||
        attempt(balance, b, 2, 3) != R::retry || b != quotas(3, 5) ||
        attempt(balance, b, 2, 3) != R::granted || balance.load() != quotas(1, 2))
        return false;
    if (attempt(balance, c, 1, 3) != R::retry || c != quotas(1, 2) ||
        attempt(balance, c, 1, 3) != R::denied ||
        attempt(balance, c, 2, 1) != R::denied ||
        attempt(balance, c, 1, 0) != R::denied ||
        attempt(balance, c, 0, 1) != R::denied || balance.load() != quotas(1, 2))
        return false;
    return attempt(balance, c, 1, 2) == R::granted && balance.load() == 0;
}

int main() {
    d2x::check(run_case(), "recompute both quotas on conflict and reject either deficit without a partial charge");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
