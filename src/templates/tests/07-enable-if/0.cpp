// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/07-enable-if/0.cpp
// Exercise/练习: templates | 07-enable-if | 限制构造函数 - enable_if
// Tips/提示: 组合整数和无符号谓词并排除 bool，检查正反两组构造断言。
// Docs/文档: https://en.cppreference.com/w/cpp/types/enable_if
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/07-enable-if.md
// Auto-Checker/自动检测命令: d2x checker templates-07-enable-if-0

// 1. 组合整数和无符号谓词并排除 bool，检查正反两组构造断言。
import std;
import d2x;

struct Sequence {
    unsigned long long value;

    template<class T, std::enable_if_t<
        D2X_YOUR_ANSWER
        && D2X_YOUR_ANSWER, int> = 0>
    explicit Sequence(T n) : value(n) {}
};

bool run_case() {
    static_assert(std::is_constructible<Sequence, unsigned>::value, "accept unsigned");
    static_assert(!std::is_constructible<Sequence, int>::value, "reject signed");
    static_assert(!std::is_constructible<Sequence, bool>::value, "reject flags");
    static_assert(!std::is_constructible<Sequence, double>::value, "reject floats");
    Sequence first(0u), next(static_cast<unsigned short>(17));
    return first.value == 0 && next.value == 17;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
