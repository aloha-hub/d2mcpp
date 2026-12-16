// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp17/tests/14-detection/0.cpp
// Exercise/练习: cpp17 | 14-detection | Expression detection with void_t and if constexpr
// Tips/提示: Match the actual const argument and choose the compile-time branch.
// Docs/文档: https://en.cppreference.com/w/cpp/types/void_t
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/14-detection.md
// Auto-Checker/自动检测命令: d2x checker cpp17-14-detection-0

// 1. Match the actual const argument and choose the compile-time branch.
import std;
import d2x;

template<class T, class = void>
struct has_size : std::false_type {};

template<class T>
struct has_size<T, std::D2X_YOUR_ANSWER<decltype(std::declval<D2X_YOUR_ANSWER>().size())>>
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
    if constexpr (D2X_YOUR_ANSWER) return x.size();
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
