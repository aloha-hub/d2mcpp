// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/02-specialization/0.cpp
// Exercise/练习: templates | 02-specialization | 全特化与偏特化 - Specialization
// Tips/提示: 拆出数组长度，再把四元素 char 数组单独映射到一列。
// Docs/文档: https://en.cppreference.com/w/cpp/language/partial_specialization
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/02-specialization.md
// Auto-Checker/自动检测命令: d2x checker templates-02-specialization-0

// 1. 拆出数组长度，再把四元素 char 数组单独映射到一列。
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
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
