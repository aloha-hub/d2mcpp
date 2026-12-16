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
        static_assert(std::is_same<decltype(lock),
                      std::unique_lock<std::shared_timed_mutex>>::value,
                      "update requires unique_lock");
        ++version;
        price = p;
    }
    std::pair<int, int> read() const {
        std::shared_lock<std::shared_timed_mutex> lock(gate);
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
    return 0;
}
