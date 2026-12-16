// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp17/tests/14-detection/0.cpp
// Exercise/练习: cpp17 | 14-detection | 检测惯用法 - void_t 与 if constexpr
// Tips/提示: 让检测对象和真实形参的 const 属性一致，再选择编译分支。
// Docs/文档: https://en.cppreference.com/w/cpp/types/void_t
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/14-detection.md
// Auto-Checker/自动检测命令: d2x checker cpp17-14-detection-0

// 1. 让检测对象和真实形参的 const 属性一致，再选择编译分支。
import std;
import d2x;

template<class T, class = void>
struct has_size : std::false_type {};

template<class T>
struct has_size<T, std::D2X_YOUR_ANSWER<decltype(std::declval<D2X_YOUR_ANSWER>().size())>>
    : std::true_type {};

struct Mutable { int size() { return 8; } };

template<class T>
std::size_t count(const T& x) {
    if constexpr (D2X_YOUR_ANSWER) return x.size();
    else return 1;
}

bool run_case() {
    static_assert(!has_size<Mutable>::value);
    return count(7) == 1 && count(Mutable{}) == 1
        && count(std::vector<int>{}) == 0
        && count(std::vector<int>{2, 4}) == 2;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
