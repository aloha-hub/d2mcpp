// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/19-aba-reclamation/1.cpp
// Exercise/练习: concurrency | 19-aba-reclamation | Break a two-bit generation tag in four updates
// Tips/提示: Advance the tag modulo four and block a wrap while a snapshot is outstanding.
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/19-aba-reclamation.md
// Auto-Checker/自动检测命令: d2x checker concurrency-19-aba-reclamation-1

// 1. Advance the tag modulo four and block a wrap while a snapshot is outstanding.
import std;
import d2x;

unsigned advance(unsigned old, unsigned id) {
    const unsigned tag = D2X_YOUR_ANSWER;
    return D2X_YOUR_ANSWER;
}

bool replace_head(std::atomic<unsigned>& head, unsigned id, bool snapshots_active) {
    unsigned old = head.load();
    unsigned next = advance(old, id);
    if (D2X_YOUR_ANSWER) return false;
    return head.compare_exchange_strong(old, next);
}

bool replay(bool guard_wrap) {
    const unsigned a = 1, b = 2, c = 3, d = 4;
    std::atomic<unsigned> head{a};
    unsigned expected = head.load();
    const unsigned stale = advance(expected, b);
    if (!replace_head(head, b, guard_wrap) || head.load() != 10 ||
        !replace_head(head, c, guard_wrap) || head.load() != 19 ||
        !replace_head(head, d, guard_wrap) || head.load() != 28)
        return false;
    const bool pushed = replace_head(head, a, guard_wrap);
    const bool accepted = head.compare_exchange_strong(expected, stale);
    if (!guard_wrap) return pushed && accepted && head.load() == 10;

    if (pushed || accepted || expected != 28 || head.load() != 28) return false;
    if (!replace_head(head, a, false) || head.load() != a) return false;
    unsigned fresh = head.load();
    return head.compare_exchange_strong(fresh, advance(fresh, d)) &&
           head.load() == 12;
}

bool run_case() {
    return replay(false) && replay(true);
}

int main() {
    d2x::check(run_case(), "reproduce a stale CAS after wrap and defer wrap until readers quiesce");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
