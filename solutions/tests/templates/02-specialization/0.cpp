// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/02-specialization/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T>
struct Columns { static constexpr std::size_t count = 1; };

template<class T, std::size_t N>
struct Columns<T[N]> { static constexpr std::size_t count = N; };

template<>
struct Columns<char[4]> { static constexpr std::size_t count = 1; };

bool run_case() {
    static_assert(Columns<int[4]>::count == 4, "four independent samples");
    static_assert(Columns<char[4]>::count == 1, "one identifier");
    return Columns<int>::count == 1 && Columns<char[3]>::count == 3
        && Columns<const char[4]>::count == 4;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
