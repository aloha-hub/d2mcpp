// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/01-template-deduction/0.cpp
// Exercise/练习: templates | 01-template-deduction | Deducing Array Types and Bounds
// Tips/提示: Preserve the bound with an array reference and return the last element using zero-based indexing.
// Docs/文档: https://en.cppreference.com/w/cpp/language/template_argument_deduction
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/01-template-deduction.md
// Auto-Checker/自动检测命令: d2x checker templates-01-template-deduction-0

// 1. Preserve the bound with an array reference and return the last element using zero-based indexing.
import std;
import d2x;

template<class T, std::size_t N>
T& last_sample(D2X_YOUR_ANSWER) {
    return D2X_YOUR_ANSWER;
}

bool run_case() {
    int row[] = {4, 7, 9};
    const short one[] = {8};
    static_assert(std::is_same<decltype(last_sample(one)), const short&>::value,
                  "preserve read-only access");
    last_sample(row) = 5;
    return row[0] == 4 && row[2] == 5 && last_sample(one) == 8
        && last_sample("abc") == '\0';
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
