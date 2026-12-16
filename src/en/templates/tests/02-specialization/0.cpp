// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/02-specialization/0.cpp
// Exercise/练习: templates | 02-specialization | Full and Partial Specialization
// Tips/提示: Extract the array bound and map a four-element char array to a single column.
// Docs/文档: https://en.cppreference.com/w/cpp/language/partial_specialization
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/02-specialization.md
// Auto-Checker/自动检测命令: d2x checker templates-02-specialization-0

// 1. Extract the array bound and map a four-element char array to a single column.
import std;
import d2x;

template<class T>
struct Columns { static constexpr std::size_t count = 1; };

template<class T, std::size_t N>
struct Columns<D2X_YOUR_ANSWER> { static constexpr std::size_t count = D2X_YOUR_ANSWER; };

template<>
struct Columns<D2X_YOUR_ANSWER> { static constexpr std::size_t count = 1; };

bool run_case() {
    static_assert(Columns<int[4]>::count == 4, "four independent samples");
    static_assert(Columns<char[4]>::count == 1, "one identifier");
    return Columns<int>::count == 1 && Columns<char[3]>::count == 3
        && Columns<const char[4]>::count == 4;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
