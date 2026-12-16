// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/24-thread-sanitizer/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

class Ledger {
    mutable std::mutex gate;
    int count = 0;
    int total = 0;
public:
    void add(int amount) {
        std::lock_guard<std::mutex> guard(gate);
        static_assert(std::is_same<decltype(guard),
                      std::lock_guard<std::mutex>>::value, "lock every update");
        ++count;
        total += amount;
    }
    std::pair<int, int> snapshot() const {
        std::lock_guard<std::mutex> guard(gate);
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
    return 0;
}
