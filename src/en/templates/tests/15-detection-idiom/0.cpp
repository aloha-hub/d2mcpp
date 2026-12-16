// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/15-detection-idiom/0.cpp
// Exercise/练习: templates | 15-detection-idiom | Detecting a Callable Contract
// Tips/提示: Probe a const filter with an integer lvalue, then check the return type and exception specification.
// Docs/文档: https://en.cppreference.com/w/cpp/types/void_t
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/15-detection-idiom.md
// Auto-Checker/自动检测命令: d2x checker templates-15-detection-idiom-0

// 1. Probe a const filter with an integer lvalue, then check the return type and exception specification.
import std;
import d2x;

template<class T>
using Result = decltype(D2X_YOUR_ANSWER);

template<class T, class = void>
struct SafeFilter : std::false_type {};

template<class T>
struct SafeFilter<T, D2X_YOUR_ANSWER>
    : std::bool_constant<D2X_YOUR_ANSWER
                      && D2X_YOUR_ANSWER> {};

struct Positive { bool operator()(int n) const noexcept { return n > 0; } };
struct Mutable { bool operator()(int) noexcept { return true; } };
struct Rvalues { bool operator()(int&&) const noexcept { return true; } };
struct Risky { bool operator()(int) const { return false; } };
struct Score { int operator()(int n) const noexcept { return n; } };

template<class T>
bool accepts(const T& filter, int value) noexcept {
    if constexpr (SafeFilter<T>::value) return filter(value);
    else return false;
}

bool run_case() {
    static_assert(SafeFilter<Positive>::value);
    static_assert(!SafeFilter<Mutable>::value && !SafeFilter<int>::value);
    static_assert(!SafeFilter<Rvalues>::value);
    static_assert(!SafeFilter<Risky>::value && !SafeFilter<Score>::value);
    return accepts(Positive{}, 5) && !accepts(Positive{}, -1)
        && !accepts(Score{}, 2) && !accepts(0, 2);
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
