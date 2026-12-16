// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp11/tests/45-dependent-names/0.cpp
// Exercise/练习: cpp11 | 45-dependent-names | 依赖名消歧 - typename 与 template
// Tips/提示: 为局部类型和成员模板调用分别补上消歧关键字。
// Docs/文档: https://en.cppreference.com/w/cpp/language/dependent_name
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/45-dependent-names.md
// Auto-Checker/自动检测命令: d2x checker cpp11-45-dependent-names-0

// 1. 为局部类型和成员模板调用分别补上消歧关键字。
import std;
import d2x;

template<class T>
struct Field {
    using value_type = T;
    T value;
    template<class U> U read() const { return static_cast<U>(value); }
};

template<class F>
long decode(const F& field) {
    D2X_YOUR_ANSWER F::value_type raw = field.value;
    return raw > 0 ? field.D2X_YOUR_ANSWER read<long>() : 0L;
}

bool run_case() {
    return decode(Field<int>{-1}) == 0 && decode(Field<short>{9}) == 9;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
