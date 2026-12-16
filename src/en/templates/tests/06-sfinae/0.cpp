// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/06-sfinae/0.cpp
// Exercise/练习: templates | 06-sfinae | Expression SFINAE
// Tips/提示: Probe the clear call in the trailing return type, discard its result and produce bool.
// Docs/文档: https://en.cppreference.com/w/cpp/language/sfinae
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/06-sfinae.md
// Auto-Checker/自动检测命令: d2x checker templates-06-sfinae-0

// 1. Probe the clear call in the trailing return type, discard its result and produce bool.
import std;
import d2x;

struct Counter {
    int n;
    void clear() { n = 0; }
};
struct Token { int clear() { return 1; } };

template<class T>
auto try_clear(T& x, int) -> D2X_YOUR_ANSWER {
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
