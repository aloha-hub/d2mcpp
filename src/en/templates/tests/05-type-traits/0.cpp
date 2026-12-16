// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/05-type-traits/0.cpp
// Exercise/练习: templates | 05-type-traits | Type Traits and Normalization
// Tips/提示: Normalize the type in the right order and apply the arithmetic predicate to the result.
// Docs/文档: https://en.cppreference.com/w/cpp/types/remove_cvref
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/05-type-traits.md
// Auto-Checker/自动检测命令: d2x checker templates-05-type-traits-0

// 1. Normalize the type in the right order and apply the arithmetic predicate to the result.
import std;
import d2x;

template<class T>
using Key = std::remove_cv_t<D2X_YOUR_ANSWER>;

template<class T>
struct NumericKey : D2X_YOUR_ANSWER {};

bool run_case() {
    using Row = const int (&)[3];
    static_assert(std::is_same<Key<Row>, int[3]>::value, "keep extent");
    static_assert(std::is_same<Key<const int* const&>, const int*>::value,
                  "preserve pointee qualifiers");
    static_assert(!std::is_same<Key<Row>, std::decay_t<Row>>::value, "array vs pointer");
    return NumericKey<const long&>::value && NumericKey<volatile double&&>::value
        && !NumericKey<Row>::value && !NumericKey<int*>::value;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
