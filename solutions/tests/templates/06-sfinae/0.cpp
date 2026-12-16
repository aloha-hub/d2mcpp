// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/06-sfinae/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Counter {
    int n;
    void clear() { n = 0; }
};
struct Token { int clear() { return 1; } };

template<class T>
auto try_clear(T& x, int) -> decltype(static_cast<void>(x.clear()), bool{}) {
    x.clear();
    return true;
}

template<class T>
bool try_clear(T&, long) { return false; }

bool run_case() {
    Counter c{7};
    const Counter locked{8};
    int scalar = 9;
    Token token;
    return try_clear(c, 0) && c.n == 0 && try_clear(token, 0)
        && !try_clear(locked, 0) && locked.n == 8
        && !try_clear(scalar, 0) && scalar == 9;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
