// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/19-template-basics/1.cpp
//
// Exercise/练习: cpp11 | 19 - template basics | 全特化与偏特化
//
// Tips/提示:
// - 全特化 `template<>` : 为某一组具体实参单独写实现
// - 偏特化 `template<typename T> struct X<T*>` : 为一类实参写实现(类模板专属)
// - 编译器总是选「最特殊」的那个版本
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/template_specialization
//   - https://en.cppreference.com/w/cpp/language/partial_specialization
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/19-template-basics.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker template-basics-1
//

import std;
import d2x;


// 主模板: 通用情况
template<typename T>
struct TypeName {
    static const char* name() { return "unknown"; }
};

// 1. 全特化: 针对 int 单独实现
template<>
struct TypeName<int> {
    static const char* name() { return "int"; }
};

// 2. 偏特化: 针对所有指针类型
template<typename T>
struct TypeName<T*> {
    static const char* name() { return "pointer"; }
};

// 3. 偏特化: 针对所有数组类型
template<typename T, std::size_t N>
struct TypeName<T[N]> {
    static const char* name() { return "array"; }
};

int main() {

    // 1. 全特化: int 命中专用版本
    d2x::check(std::string(TypeName<int>::name()) == "int", "TypeName<int> == \"int\"");

    // 2. 其他类型走主模板
    d2x::check(std::string(TypeName<double>::name()) == "unknown", "TypeName<double> == \"unknown\"");

    // 3. 偏特化: 任意指针类型都命中
    d2x::check(std::string(TypeName<int*>::name()) == "pointer", "TypeName<int*> == \"pointer\"");
    d2x::check(std::string(TypeName<double*>::name()) == "pointer", "TypeName<double*> == \"pointer\"");

    // 4. 偏特化: 数组
    d2x::check(std::string(TypeName<int[3]>::name()) == "array", "TypeName<int[3]> == \"array\"");

    // 5. 最特殊的优先: int* 同时满足「指针」和「可全特化」, 这里指针偏特化胜出
    d2x::check(std::string(TypeName<char*>::name()) == "pointer", "TypeName<char*> == \"pointer\"");

    // 6. 补一个全特化: 让 void 也有名字
    //    (在下面补上 `template<> struct TypeName<void> { ... }`, 返回 "void")
    d2x::check(std::string(TypeName<void>::name()) == "void", "TypeName<void> == \"void\"");

    d2x::wait();

    return 0;
}
