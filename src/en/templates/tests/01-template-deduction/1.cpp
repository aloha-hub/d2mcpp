// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/01-template-deduction/1.cpp
// Exercise/练习: templates | 01-template-deduction | Let the sample row choose the type
// Tips/提示: Put the fallback in a non-deduced context and return it on an out-of-range read.
// Docs/文档: https://en.cppreference.com/w/cpp/language/template_argument_deduction
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/01-template-deduction.md
// Auto-Checker/自动检测命令: d2x checker templates-01-template-deduction-1

// 1. Put the fallback in a non-deduced context and return it on an out-of-range read.
import std;
import d2x;

template<class T>
struct Identity { using type = D2X_YOUR_ANSWER; };

template<class T, std::size_t N>
T sample_or(const std::array<T, N>& row, std::size_t i,
            D2X_YOUR_ANSWER fallback) {
    return D2X_YOUR_ANSWER ? row[i] : fallback;
}

bool run_case() {
    const std::array<short, 2> levels{{4, 8}};
    std::array<std::string, 1> labels{{"live"}};
    std::array<short, 0> none{};
    static_assert(std::is_same<decltype(sample_or(levels, 1, -1)), short>::value,
                  "the row determines the type");
    static_assert(std::is_same<decltype(sample_or(labels, 1, "?")),
                               std::string>::value, "return an owned string");
    return sample_or(levels, 1, -1) == 8 && sample_or(levels, 2, -1) == -1
        && sample_or(none, 0, 9) == 9 && sample_or(labels, 0, "?") == "live"
        && sample_or(labels, 1, "?") == "?";
}

int main() {
    d2x::check(run_case(), "sample type or fallback mismatch");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
