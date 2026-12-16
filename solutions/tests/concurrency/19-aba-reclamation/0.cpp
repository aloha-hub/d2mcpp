// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/19-aba-reclamation/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

unsigned packed(unsigned generation, unsigned id) {
    return (generation << 2) | id;
}

bool run_case() {
    const unsigned a = 1, b = 2, c = 3;
    unsigned next[] = {0, b, c, 0};
    std::atomic<unsigned> plain{a}, tagged{packed(0, a)};
    unsigned old = plain.load();
    unsigned snapshot = tagged.load();
    const unsigned stale = next[old];

    auto change = std::async(std::launch::async, [&] {
        plain.store(b);
        tagged.store(packed(1, b));
        plain.store(c);
        tagged.store(packed(2, c));
        next[a] = c;
        plain.store(a);
        tagged.store(packed(3, a));
    });
    change.get();

    const bool accepted = plain.compare_exchange_strong(old, stale);
    const bool rejected = !tagged.compare_exchange_strong(
        snapshot, packed(1, stale));
    if (!accepted || plain.load() != b || !rejected
        || snapshot != packed(3, a)) return false;
    const unsigned current = snapshot & 3u;
    const unsigned generation = snapshot >> 2;
    const unsigned desired = packed(generation + 1, next[current]);
    return tagged.compare_exchange_strong(snapshot, desired)
        && tagged.load() == packed(4, c);
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
