// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/06-sfinae/1.cpp
// Exercise/练习: templates | 06-sfinae | Read queue depth in priority order
// Tips/提示: Build three priority tags and test conversion to int for pending and count on a const queue.
// Docs/文档: https://en.cppreference.com/w/cpp/language/sfinae
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/06-sfinae.md
// Auto-Checker/自动检测命令: d2x checker templates-06-sfinae-1

// 1. Build three priority tags and test conversion to int for pending and count on a const queue.
import std;
import d2x;

template<int N> struct Rank : D2X_YOUR_ANSWER {};
template<> struct Rank<0> {};

template<class T>
auto pending(const T& q, Rank<2>) -> decltype(D2X_YOUR_ANSWER) {
    return static_cast<int>(q.pending());
}

template<class T>
auto pending(const T& q, Rank<1>) -> decltype(D2X_YOUR_ANSWER) {
    return static_cast<int>(q.count());
}

template<class T>
int pending(const T&, Rank<0>) { return -1; }

struct Modern {
    mutable int reads;
    short pending() const { ++reads; return 0; }
    int count() const { return 42; }
};

struct Legacy {
    void pending() const {}
    int count() const { return 3; }
};

struct MutableOnly { int pending() { return 5; } };

bool run_case() {
    Modern q{0};
    using Start = D2X_YOUR_ANSWER;
    static_assert(std::is_same<decltype(pending(q, Start{})), int>::value,
                  "normalize the result");
    return pending(q, Start{}) == 0 && q.reads == 1
        && pending(Legacy{}, Start{}) == 3
        && pending(MutableOnly{}, Start{}) == -1 && pending(7, Start{}) == -1;
}

int main() {
    d2x::check(run_case(), "queue priority or read count mismatch");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
