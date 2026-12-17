// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/13-cas-budget/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

unsigned quotas(unsigned slots, unsigned pages) {
    return (slots << 8) | pages;
}

enum class Result { granted, denied, retry };

Result attempt(std::atomic<unsigned>& balance, unsigned& seen,
               unsigned slots, unsigned pages) {
    const unsigned free_slots = seen >> 8;
    const unsigned free_pages = seen & 255u;
    if (!slots || !pages || slots > free_slots || pages > free_pages)
        return Result::denied;
    const unsigned target = quotas(free_slots - slots, free_pages - pages);
    if (balance.compare_exchange_strong(seen, target, std::memory_order_relaxed))
        return Result::granted;
    return Result::retry;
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
    return 0;
}
