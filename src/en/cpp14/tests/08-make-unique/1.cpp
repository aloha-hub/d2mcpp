// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp14/tests/08-make-unique/1.cpp
// Exercise/练习: cpp14 | 08-make-unique | Preserving a live connection on replacement failure
// Tips/提示: Construct a candidate, transfer after the handshake and verify lifetime counts.
// Docs/文档: https://en.cppreference.com/w/cpp/memory/unique_ptr/make_unique
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/08-make-unique.md
// Auto-Checker/自动检测命令: d2x checker cpp14-08-make-unique-1

// 1. Construct a candidate, transfer after the handshake and verify lifetime counts.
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
    auto candidate = D2X_YOUR_ANSWER;
    if (!ok) throw std::runtime_error("handshake");
    return D2X_YOUR_ANSWER;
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
    active = D2X_YOUR_ANSWER;
    if (live != 1 || next || !active) return false;
    active.reset();
    return live == 0;
}

int main() {
    d2x::check(run_case(), "failed connect must preserve the original and destroy the candidate");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
