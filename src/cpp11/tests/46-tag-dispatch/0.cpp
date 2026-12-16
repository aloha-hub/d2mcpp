// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp11/tests/46-tag-dispatch/0.cpp
// Exercise/练习: cpp11 | 46-tag-dispatch | 标签分发 - tag dispatch
// Tips/提示: 只对分类类型做退化，并构造正确的标签对象。
// Docs/文档: https://en.cppreference.com/w/cpp/types/is_integral
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/46-tag-dispatch.md
// Auto-Checker/自动检测命令: d2x checker cpp11-46-tag-dispatch-0

// 1. 只对分类类型做退化，并构造正确的标签对象。
import std;
import d2x;

int resolve(int id, std::true_type) { return id; }
int resolve(const std::string& s, std::false_type) {
    return s == "blue" ? 7 : -1;
}

template<class T>
int lookup(T&& x) {
    using Plain = typename std::D2X_YOUR_ANSWER<T>::type;
    using Tag = typename std::is_integral<D2X_YOUR_ANSWER>::type;
    return resolve(std::forward<T>(x), D2X_YOUR_ANSWER);
}

bool run_case() {
    const short id = 3;
    return lookup(id) == 3 && lookup(9) == 9
        && lookup("blue") == 7 && lookup(std::string("red")) == -1;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
