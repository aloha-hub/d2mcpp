// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/14-detection/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T, class = void>
struct has_size : std::false_type {};

template<class T>
struct has_size<T, std::void_t<decltype(std::declval<const T&>().size())>>
    : std::true_type {};

struct Mutable { int size() { return 8; } };

template<class T>
std::size_t count(const T& x) {
    if constexpr (has_size<T>::value) return x.size();
    else return 1;
}

bool run_case() {
    static_assert(!has_size<Mutable>::value);
    return count(7) == 1 && count(Mutable{}) == 1
        && count(std::vector<int>{}) == 0
        && count(std::vector<int>{2, 4}) == 2;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
