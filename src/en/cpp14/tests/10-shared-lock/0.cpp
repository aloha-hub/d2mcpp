// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp14/tests/10-shared-lock/0.cpp
// Exercise/练习: cpp14 | 10-shared-lock | Consistent snapshots with shared_lock
// Tips/提示: Acquire shared ownership to read and exclusive ownership to update.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/shared_lock
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/10-shared-lock.md
// Auto-Checker/自动检测命令: d2x checker cpp14-10-shared-lock-0

// 1. Acquire shared ownership to read and exclusive ownership to update.
import std;
import d2x;

class Quote {
    mutable std::shared_timed_mutex gate;
    int version = 0;
    int price = 0;
public:
    void update(int p) {
        std::D2X_YOUR_ANSWER<std::shared_timed_mutex> lock(gate);
        static_assert(std::is_same<decltype(lock),
                      std::unique_lock<std::shared_timed_mutex>>::value,
                      "update requires unique_lock");
        ++version;
        price = p;
    }
    std::pair<int, int> read() const {
        std::D2X_YOUR_ANSWER<std::shared_timed_mutex> lock(gate);
        static_assert(std::is_same<decltype(lock),
                      std::shared_lock<std::shared_timed_mutex>>::value,
                      "read requires shared_lock");
        return {version, price};
    }
};

bool run_case() {
    Quote q;
    q.update(10);
    auto f = std::async(std::launch::async, [&] { return q.read(); });
    q.update(20);
    auto s = f.get();
    return (s == std::make_pair(1, 10) || s == std::make_pair(2, 20))
        && q.read() == std::make_pair(2, 20);
}

int main() {
    d2x::check(run_case(), "snapshot must be (1, 10) or (2, 20), final (2, 20)");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
