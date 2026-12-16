// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/03-dependent-names/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T>
struct Storage {
    template<std::size_t N>
    using Block = std::array<T, N>;
};

template<class S, std::size_t N>
struct Cache : S {
    typename S::template Block<N> slots{};
};

bool run_case() {
    Cache<Storage<long>, 2> a;
    Cache<Storage<char>, 0> b;
    static_assert(std::is_same<decltype(a.slots), std::array<long, 2>>::value,
                  "use the storage policy");
    a.slots[1] = 9;
    return a.slots[0] == 0 && a.slots[1] == 9 && b.slots.empty();
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
