// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/10-shared-lock/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

class Quote {
    mutable std::shared_timed_mutex gate;
    int version = 0;
    int price = 0;
public:
    void update(int p) {
        std::unique_lock<std::shared_timed_mutex> lock(gate);
        ++version;
        price = p;
    }
    std::pair<int, int> read() const {
        std::shared_lock<std::shared_timed_mutex> lock(gate);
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
    d2x::check(run_case(), "run_case()");
    return 0;
}
