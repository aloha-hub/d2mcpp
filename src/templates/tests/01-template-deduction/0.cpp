// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/01-template-deduction/0.cpp
// Exercise/练习: templates | 01-template-deduction | 从数组推导类型与长度 - Template argument deduction
// Tips/提示: 用数组引用保留长度，返回从零开始编号的最后一个元素。
// Docs/文档: https://en.cppreference.com/w/cpp/language/template_argument_deduction
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/01-template-deduction.md
// Auto-Checker/自动检测命令: d2x checker templates-01-template-deduction-0

// 1. 用数组引用保留长度，返回从零开始编号的最后一个元素。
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
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
