// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/06-sfinae/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<int N> struct Rank : Rank<N - 1> {};
template<> struct Rank<0> {};

template<class T>
auto pending(const T& q, Rank<2>) -> decltype(static_cast<int>(q.pending())) {
    return static_cast<int>(q.pending());
}

template<class T>
auto pending(const T& q, Rank<1>) -> decltype(static_cast<int>(q.count())) {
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
    using Start = Rank<2>;
    static_assert(std::is_same<decltype(pending(q, Start{})), int>::value,
                  "normalize the result");
    return pending(q, Start{}) == 0 && q.reads == 1
        && pending(Legacy{}, Start{}) == 3
        && pending(MutableOnly{}, Start{}) == -1 && pending(7, Start{}) == -1;
}

int main() {
    d2x::check(run_case(), "queue priority or read count mismatch");
    return 0;
}
