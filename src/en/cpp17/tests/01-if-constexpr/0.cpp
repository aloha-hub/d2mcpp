// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/01-if-constexpr/0.cpp
//
// Exercise/练习: cpp17 | 01 - if constexpr | 编译期分支
//
// Tips/提示:
// - `if constexpr (cond)` 在编译期求值, 只实例化被选中那一支的代码
// - 普通 `if` 也会在编译期折常量, 但**两支都必须能编译**; if constexpr 不需要
// - 条件必须是常量表达式, 通常依赖模板参数或其它编译期常量
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/if#Constexpr_if
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/01-if-constexpr.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker if-constexpr
//

import std;
import d2x;


// 按类型选择不同的实现.
// 普通 if 做不到: 当 T = int 时, `x.size()` 这一支根本无法编译.
template<typename T>
std::size_t describe(const T& x) {
    if (D2X_YOUR_ANSWER (std::is_integral_v<T>)) {   // 提示: 要让这一支在编译期就被丢弃
        return 1;
    } else {
        return x.size();
    }
}

int main() {

    // 1. 整型走第一条分支, 不会去编译 x.size()
    d2x::check_eq(describe(42), 1, "describe(42) == 1");

    // 2. 字符串走第二条分支
    d2x::check_eq(describe(std::string("hello")), 5, "describe(string) == 5");

    // 3. vector 同理
    d2x::check_eq(describe(std::vector<int>{1, 2, 3}), 3, "describe(vector) == 3");

    // 4. 条件必须是常量表达式: 用变量做条件的普通 if 无法丢弃分支
    //    （这里用 static_assert 确认编译期性质）
    static_assert(std::is_integral_v<int>, "int 是整型");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
