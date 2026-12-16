// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/00-template-basics/0.cpp
// Exercise/练习: templates | 00-template-basics | 模板基础 - Template basics
// Tips/提示: 让存储和函数形参共享 T、N，再用元素类型的值初始化结果做比较。
// Docs/文档: https://en.cppreference.com/w/cpp/language/templates
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/00-template-basics.md
// Auto-Checker/自动检测命令: d2x checker templates-00-template-basics-0

// 1. 让存储和函数形参共享 T、N，再用元素类型的值初始化结果做比较。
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
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
