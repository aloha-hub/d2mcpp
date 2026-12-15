// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/21-sfinae/0.cpp
//
// Exercise/练习: cpp11 | 21 - SFINAE | 替换失败不是错误
//
// Tips/提示:
// - SFINAE = Substitution Failure Is Not An Error: 模板参数替换失败时只丢弃该候选, 不报错
// - `std::enable_if_t<cond, T>` 只在 cond 为真时才存在 `type`, 否则替换失败
// - 把 enable_if 放进返回类型或额外模板参数, 就能按条件「开关」一个重载
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/sfinae
//   - https://en.cppreference.com/w/cpp/types/enable_if
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/21-sfinae.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker sfinae
//

import std;
import d2x;


// 只对整型开放: 用 enable_if 把非整型的候选「关掉」
template<typename T>
std::enable_if_t<D2X_YOUR_ANSWER, std::string>       // 提示: 条件是「T 是整型」
classify(T) {
    return "integral";
}

// 只对浮点开放
template<typename T>
std::enable_if_t<std::is_floating_point_v<T>, std::string>
classify(T) {
    return "floating";
}

int main() {

    // 1. 整型命中第一个重载
    d2x::check(classify(42) == "integral", "classify(42) == \"integral\"");

    // 2. 浮点命中第二个
    d2x::check(classify(3.14) == "floating", "classify(3.14) == \"floating\"");

    // 3. 两个重载互斥: 同一次调用只有一个存活候选
    d2x::check(classify(1L) == "integral", "classify(1L) == \"integral\"");

    // 4. enable_if 的实质: 条件为假时 type 不存在, 于是替换失败
    static_assert(std::is_same_v<std::enable_if_t<true, int>, int>,
                  "enable_if_t<true, int> == int");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}