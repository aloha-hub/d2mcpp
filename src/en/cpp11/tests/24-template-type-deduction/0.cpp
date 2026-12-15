// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/24-template-type-deduction/0.cpp
//
// Exercise/练习: cpp11 | 24 - template type deduction | 模板类型推导三种情景
//
// Tips/提示:
// - 情景一 `ParamType` 是 `T&` / `T*`: 实参的引用被忽略, const 被保留
// - 情景二 `ParamType` 是 `T&&`(通用引用): 左值实参让 T 推导成**左值引用**
// - 情景三 `ParamType` 是 `T`(按值): 引用被忽略, const / volatile 也被丢弃
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/template_argument_deduction
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/24-template-type-deduction.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker template-type-deduction
//

import std;
import d2x;


// 这三个模板是「探针」: 把推导出的 T 装进 type_of, 于是
// decltype(探针(实参))::type 就是编译器实际推导出的 T。
// （直接返回 T 不行 —— decltype 对非类类型的结果会丢掉 cv 限定。）

template<typename T> struct type_of { using type = T; };

template<typename T> type_of<T> probe_ref(T&);     // 情景一: ParamType 形如 T&
template<typename T> type_of<T> probe_univ(T&&);   // 情景二: ParamType 形如 T&&(通用引用)
template<typename T> type_of<T> probe_val(T);      // 情景三: ParamType 就是 T(按值)

int main() {

    int x = 27;
    const int cx = x;
    const int& rx = cx;

    // 1. 情景一(T&): 传 x / cx / rx, T 分别推导成什么?
    static_assert(std::is_same_v<decltype(probe_ref(x))::type, D2X_YOUR_ANSWER>,
                  "probe_ref(x) 的 T");
    static_assert(std::is_same_v<decltype(probe_ref(cx))::type, D2X_YOUR_ANSWER>,
                  "probe_ref(cx) 的 T");
    static_assert(std::is_same_v<decltype(probe_ref(rx))::type, D2X_YOUR_ANSWER>,
                  "probe_ref(rx) 的 T —— 实参是引用, 引用会被忽略");

    // 2. 情景二(T&&): 左值让 T 变成引用类型, 右值则不是
    static_assert(std::is_same_v<decltype(probe_univ(x))::type, D2X_YOUR_ANSWER>,
                  "probe_univ(x) 的 T —— 左值实参");
    static_assert(std::is_same_v<decltype(probe_univ(27))::type, D2X_YOUR_ANSWER>,
                  "probe_univ(27) 的 T —— 右值实参");

    // 3. 情景三(按值): const 被彻底丢弃, 因为形参是独立的一份拷贝
    static_assert(std::is_same_v<decltype(probe_val(cx))::type, D2X_YOUR_ANSWER>,
                  "probe_val(cx) 的 T —— 按值传参丢掉 const");

    d2x::check(true, "模板类型推导三种情景");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
