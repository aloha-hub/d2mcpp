// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/01-template-deduction/1.cpp
// Exercise/练习: templates | 01-template-deduction | 只让采样行决定类型
// Tips/提示: 用非推导语境接收后备值，越界时按元素类型返回它。
// Docs/文档: https://en.cppreference.com/w/cpp/language/template_argument_deduction
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/01-template-deduction.md
// Auto-Checker/自动检测命令: d2x checker templates-01-template-deduction-1

// 1. 用非推导语境接收后备值，越界时按元素类型返回它。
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
    d2x::wait(); // 2. 通过检查后删除本行。
    return 0;
}
