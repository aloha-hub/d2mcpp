// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/19-aba-reclamation/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

unsigned advance(unsigned old, unsigned id) {
    const unsigned tag = ((old >> 3) + 1u) & 3u;
    return (tag << 3) | id;
}

bool replace_head(std::atomic<unsigned>& head, unsigned id, bool snapshots_active) {
    unsigned old = head.load();
    unsigned next = advance(old, id);
    if (snapshots_active && (next >> 3) == 0) return false;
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
    return 0;
}
