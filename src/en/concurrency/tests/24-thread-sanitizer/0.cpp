// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/24-thread-sanitizer/0.cpp
// Exercise/练习: concurrency | 24-thread-sanitizer | ThreadSanitizer lab for a concurrent ledger
// Tips/提示: Use scoped guards on both paths. Check coherence and the final count.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/lock_guard
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/24-thread-sanitizer.md
// Auto-Checker/自动检测命令: d2x checker concurrency-24-thread-sanitizer-0

// 1. Use scoped guards on both paths. Check coherence and the final count.
import std;
import d2x;

class Ledger {
    mutable std::mutex gate;
    int count = 0;
    int total = 0;
public:
    void add(int amount) {
        std::D2X_YOUR_ANSWER<std::mutex> guard(gate);
        static_assert(std::is_same<decltype(guard),
                      std::lock_guard<std::mutex>>::value, "lock every update");
        ++count;
        total += amount;
    }
    std::pair<int, int> snapshot() const {
        std::D2X_YOUR_ANSWER<std::mutex> guard(gate);
        static_assert(std::is_same<decltype(guard),
                      std::lock_guard<std::mutex>>::value, "lock the whole snapshot");
        return {count, total};
    }
};

bool run_case() {
    Ledger ledger;
    auto write = [&] {
        for (int i = 0; i < 1000; ++i) ledger.add(3);
    };
    auto first = std::async(std::launch::async, write);
    auto second = std::async(std::launch::async, write);
    bool coherent = true;
    for (int i = 0; i < 200; ++i) {
        auto s = ledger.snapshot();
        if (s.second != 3 * s.first) coherent = false;
    }
    first.get();
    second.get();
    return coherent && ledger.snapshot() == std::make_pair(2000, 6000);
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
