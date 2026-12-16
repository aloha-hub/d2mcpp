// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/03-dependent-names/0.cpp
// Exercise/练习: templates | 03-dependent-names | Disambiguating Dependent Names
// Tips/提示: Mark the member template and the resulting type in the qualified name.
// Docs/文档: https://en.cppreference.com/w/cpp/language/dependent_name
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/03-dependent-names.md
// Auto-Checker/自动检测命令: d2x checker templates-03-dependent-names-0

// 1. Mark the member template and the resulting type in the qualified name.
import std;
import d2x;

template<class T>
struct Storage {
    template<std::size_t N>
    using Block = std::array<T, N>;
};

template<class S, std::size_t N>
struct Cache : S {
    D2X_YOUR_ANSWER S::D2X_YOUR_ANSWER Block<N> slots{};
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
