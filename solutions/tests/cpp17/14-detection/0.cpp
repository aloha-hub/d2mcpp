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
struct LvalueOnly {
    std::size_t size() const & { return 4; }
    std::size_t size() const && = delete;
};
struct RvalueOnly {
    std::size_t size() const && { return 7; }
};

template<class T>
std::size_t count(const T& x) {
    if constexpr (has_size<T>::value) return x.size();
    else return 1;
}

bool run_case() {
    static_assert(!has_size<Mutable>::value, "requires const access");
    static_assert(has_size<LvalueOnly>::value, "detect size on const T&");
    static_assert(!has_size<RvalueOnly>::value, "reject rvalue-only size");
    if (count(LvalueOnly{}) != 4 || count(RvalueOnly{}) != 1) return false;
    return count(7) == 1 && count(Mutable{}) == 1
        && count(std::vector<int>{}) == 0
        && count(std::vector<int>{2, 4}) == 2;
}

int main() {
    d2x::check(run_case(), "count must call size on const lvalues and use 1 otherwise");
    return 0;
}
