// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/21-sfinae/1.cpp
//
// Exercise/练习: cpp11 | 21 - SFINAE | void_t 探测成员是否存在
//
// Tips/提示:
// - `std::void_t<Ts...>` 把任意类型列表变成 void; 配合偏特化可以「探测某个表达式是否合法」
// - 主模板给默认值 false, 偏特化用 void_t 包住待探测表达式, 合法才匹配上
// - 这是 C++17 之前写类型萃取(all traits)的基本手法
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/types/void_t
//   - https://en.cppreference.com/w/cpp/language/sfinae
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/21-sfinae.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker sfinae-1
//

import std;
import d2x;


// 默认: 没有 size 成员
template<typename T, typename = void>
struct has_size : std::false_type {};

// 偏特化: 如果 `decltype(std::declval<T>().size())` 合法, 就匹配这一版
template<typename T>
struct has_size<T, D2X_YOUR_ANSWER> : std::true_type {};   // 提示: 用 void_t 包住那个 decltype

struct WithSize {
    std::size_t size() const { return 3; }
};

struct NoSize {
    int value = 1;
};

int main() {

    // 1. 有 size() 的类型 -> true
    d2x::check(has_size<WithSize>::value, "has_size<WithSize>");

    // 2. 没有 size() 的类型 -> false
    d2x::check(!has_size<NoSize>::value, "!has_size<NoSize>");

    // 3. 标准库容器都有 size()
    d2x::check(has_size<std::vector<int>>::value, "has_size<vector<int>>");
    d2x::check(!has_size<int>::value, "!has_size<int>");

    // 4. 与 C++17 的 is_detected 风格对比: 用 _v 后缀的变量模板写法
    //    (C++11 里没有 is_detected, 所以自己写)
    static_assert(has_size<WithSize>::value, "编译期就能判定");

    d2x::wait();

    return 0;
}