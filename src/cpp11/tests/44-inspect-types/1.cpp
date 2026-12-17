// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp11/tests/44-inspect-types/1.cpp
// Exercise/练习: cpp11 | 44-inspect-types | 一对括号决定能否写回原对象
// Tips/提示: 用返回类型保留可写性，区分成员声明与访问表达式。
// Docs/文档: https://en.cppreference.com/w/cpp/language/decltype
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/44-inspect-types.md
// Auto-Checker/自动检测命令: d2x checker cpp11-44-inspect-types-1

// 1. 用返回类型保留可写性，区分成员声明与访问表达式。
import std;
import d2x;

struct Record { int id; };

template<class T>
auto read_id(T& row) -> decltype(D2X_YOUR_ANSWER) {
    return row.id;
}

bool run_case() {
    Record row{7};
    const Record& frozen = row;
    static_assert(std::is_same<decltype(frozen.id), D2X_YOUR_ANSWER>::value,
                  "declared member type");
    static_assert(std::is_same<decltype(read_id(frozen)), const int&>::value,
                  "preserve const");
    static_assert(std::is_same<decltype(read_id(row)), int&>::value,
                  "preserve lvalue");
    int backup = read_id(row);
    read_id(row) = 9;
    return &read_id(frozen) == &row.id && backup == 7 && frozen.id == 9;
}

int main() {
    d2x::check(run_case(), "read_id must alias the original field and preserve const");
    d2x::wait(); // 2. 通过检查后删除本行。
    return 0;
}
