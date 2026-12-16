// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/concurrency/tests/19-aba-reclamation/0.cpp
// Exercise/练习: concurrency | 19-aba-reclamation | 重现 ABA 与版本标记 - ABA and reclamation
// Tips/提示: 把版本和两位下标打包，失败后解码实际下标并用新版本重试。
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/19-aba-reclamation.md
// Auto-Checker/自动检测命令: d2x checker concurrency-19-aba-reclamation-0

// 1. 把版本和两位下标打包，失败后解码实际下标并用新版本重试。
import std;
import d2x;

unsigned packed(unsigned generation, unsigned id) {
    return D2X_YOUR_ANSWER;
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
    const unsigned current = D2X_YOUR_ANSWER;
    const unsigned generation = snapshot >> 2;
    const unsigned desired = packed(D2X_YOUR_ANSWER, next[current]);
    return tagged.compare_exchange_strong(snapshot, desired)
        && tagged.load() == packed(4, c);
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
