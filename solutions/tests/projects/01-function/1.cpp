// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/projects/tests/01-function/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct CopyError {};
struct Counter {
    int value;
    bool& fail;
    Counter(int start, bool& flag) : value(start), fail(flag) {}
    Counter(const Counter& rhs) : value(rhs.value), fail(rhs.fail) {
        if (fail) throw CopyError{};
    }
    int operator()() { return ++value; }
};

struct Hooks {
    std::function<int()> open, close;

    void replace(const Hooks& source) {
        Hooks next = source;  // both copies may throw
        open.swap(next.open);
        close.swap(next.close);
    }
};

bool run_case() {
    bool first = false, second = false;
    Hooks active{Counter(0, first), Counter(10, second)};
    Hooks proposed{Counter(20, first), Counter(30, second)};
    if (active.open() != 1 || active.close() != 11) return false;

    second = true;  // copy of the first target succeeds
    try { active.replace(proposed); return false; }
    catch (const CopyError&) {}
    if (active.open() != 2 || active.close() != 12) return false;

    second = false;
    first = true;
    try { active.replace(proposed); return false; }
    catch (const CopyError&) {}
    if (active.open() != 3 || active.close() != 13) return false;

    first = false;
    active.replace(proposed);
    active.replace(active);
    if (active.open() != 21 || active.close() != 31) return false;
    if (proposed.open() != 21 || proposed.close() != 31) return false;
    active.replace(Hooks{});
    if (active.open || active.close) return false;
    try { (void)active.open(); }
    catch (const std::bad_function_call&) { return true; }
    return false;
}

int main() {
    d2x::check(run_case(), "a failed replacement must preserve both callback states");
    return 0;
}
