// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/15-detection-idiom/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T>
using Result = decltype(std::declval<const T&>()(std::declval<int&>()));

template<class T, class = void>
struct SafeFilter : std::false_type {};

template<class T>
struct SafeFilter<T, std::void_t<Result<T>>>
    : std::bool_constant<std::is_same_v<Result<T>, bool>
                      && noexcept(std::declval<const T&>()(std::declval<int&>()))> {};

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
    return 0;
}
