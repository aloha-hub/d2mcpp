// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/02-inline-variables/0.cpp
//
// Exercise/练习: cpp17 | 02 - inline variables | 内联变量
//
// Tips/提示:
// - `inline` 变量在头文件里定义, 多个翻译单元共享**同一个**对象
// - 类内静态成员可以写成 `static inline T x = ...;`, 不需要在 .cpp 里再定义一次
// - `constexpr` 静态成员隐含 inline, 所以 C++17 起也不必额外定义
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/inline
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/02-inline-variables.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker inline-variables
//

import std;
import d2x;


struct Config {
    // 类内静态成员: C++17 起可以直接用 inline 就地定义
    static D2X_YOUR_ANSWER name;      // 提示: 让它在类内就能完成定义

    static constexpr int version = 3;
};

// 旧写法需要在这里再定义一次:
// const char* Config::name = "d2mcpp";

int main() {

    // 1. 直接使用, 不需要在类外重复定义
    d2x::check(std::string(Config::name) == "d2mcpp", "Config::name == \"d2mcpp\"");

    // 2. constexpr 静态成员隐含 inline
    d2x::check_eq(Config::version, 3, "Config::version == 3");

    // 3. 内联变量的地址在程序里唯一
    const auto* p1 = &Config::version;
    const auto* p2 = &Config::version;
    d2x::check(p1 == p2, "内联变量地址唯一");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
