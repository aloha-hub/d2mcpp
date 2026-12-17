// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp14/tests/08-make-unique/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Channel {
    int& live;
    explicit Channel(int& n) : live(n) { ++live; }
    ~Channel() { --live; }
    Channel(const Channel&) = delete;
    Channel& operator=(const Channel&) = delete;
};

std::unique_ptr<Channel> connect(int& n, bool ok) {
    auto candidate = std::make_unique<Channel>(n);
    if (!ok) throw std::runtime_error("handshake");
    return candidate;
}

bool run_case() {
    int live = 0;
    auto active = connect(live, true);
    auto* original = active.get();
    try { active = connect(live, false); return false; }
    catch (const std::runtime_error&) {}
    if (live != 1 || active.get() != original) return false;
    auto next = connect(live, true);
    if (live != 2) return false;
    active = std::move(next);
    if (live != 1 || next || !active) return false;
    active.reset();
    return live == 0;
}

int main() {
    d2x::check(run_case(), "failed connect must preserve the original and destroy the candidate");
    return 0;
}
