// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/13-cas-budget/0.cpp
// Exercise/练习: concurrency | 13-cas-budget | Conditional reservations with compare_exchange
// Tips/提示: Recheck capacity and recompute the target on every retry.
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/13-cas-budget.md
// Auto-Checker/自动检测命令: d2x checker concurrency-13-cas-budget-0

// 1. Recheck capacity and recompute the target on every retry.
import std;
import d2x;

bool reserve(std::atomic<int>& left, int n) {
    if (n <= 0) return false;
    int seen = left.load(std::memory_order_relaxed);
    while (D2X_YOUR_ANSWER) {
        if (left.D2X_YOUR_ANSWER(seen, D2X_YOUR_ANSWER,
                std::memory_order_relaxed, std::memory_order_relaxed))
            return true;
    }
    return false;
}

bool run_case() {
    std::atomic<int> left{5};
    auto a = std::async(std::launch::async, [&] { return reserve(left, 3); });
    bool b = reserve(left, 3);
    return a.get() != b && left.load() == 2 && !reserve(left, 0)
        && reserve(left, 2) && !reserve(left, 1) && left.load() == 0;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
