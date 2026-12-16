// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/00-template-basics/0.cpp
// Exercise/练习: templates | 00-template-basics | Template Basics
// Tips/提示: Use T and N in both storage and the function parameter, then compare with a value-initialized element.
// Docs/文档: https://en.cppreference.com/w/cpp/language/templates
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/00-template-basics.md
// Auto-Checker/自动检测命令: d2x checker templates-00-template-basics-0

// 1. Use T and N in both storage and the function parameter, then compare with a value-initialized element.
import std;
import d2x;

template<class T, std::size_t N>
struct Batch {
    D2X_YOUR_ANSWER values;
};

template<class T, std::size_t N>
std::size_t count_zero(const D2X_YOUR_ANSWER& batch) {
    std::size_t count = 0;
    for (const auto& value : batch.values) {
        if (value == D2X_YOUR_ANSWER) ++count;
    }
    return count;
}

bool run_case() {
    Batch<int, 3> a{{{0, 4, 0}}};
    Batch<char, 2> b{{{'0', '1'}}};
    Batch<int, 0> empty{};
    static_assert(!std::is_same<decltype(a), decltype(empty)>::value, "extent matters");
    return count_zero(a) == 2 && count_zero(b) == 0 && count_zero(empty) == 0;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
