// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/25-universal-reference-overload/1.cpp
//
// Exercise/练习: cpp11 | 25 - universal reference overload | 用 enable_if 约束通用引用
//
// Tips/提示:
// - 用 `enable_if_t<条件, int> = 0` 作为额外模板参数, 可以「关掉」模板对某些类型的匹配
// - 条件里要先用 `std::decay_t` 去掉引用与 cv —— 左值传进来 T 是 `int&`, 直接判断会出错
// - 典型条件: `!is_integral` 让整型走非模板重载, 模板只服务其余类型
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/types/enable_if
//   - https://en.cppreference.com/w/cpp/types/decay
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/25-universal-reference-overload.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker universal-reference-overload-1
//

import std;
import d2x;


int via_int  = 0;
int via_tmpl = 0;

// 1. 受约束的通用引用: 只服务非整型参数
//    在 enable_if 里补上正确条件, 让整型不再被它抢走
template<typename T,
         std::enable_if_t<D2X_YOUR_ANSWER, int> = 0>
void handle(T&& v) {
    ++via_tmpl;
    (void)v;
}

// 2. 整型走这个版本(非模板, 精确匹配)
void handle(int i) {
    ++via_int;
    (void)i;
}

int main() {

    // 1. 整型应走 handle(int)
    handle(42);
    d2x::check_eq(via_int, 1, "int 走 handle(int)");
    d2x::check_eq(via_tmpl, 0, "int 不应走模板");

    // 2. 左值整型同样应走 handle(int)
    int n = 7;
    handle(n);
    d2x::check_eq(via_int, 2, "左值 int 也走 handle(int)");

    // 3. short 现在也应走 int 版本(模板已对整型关闭)
    handle(static_cast<short>(3));
    d2x::check_eq(via_int, D2X_YOUR_ANSWER, "short 现在应走 int 版本");

    // 4. 非整型仍由模板处理
    handle(std::string("hi"));
    d2x::check_eq(via_tmpl, 1, "字符串走模板");

    // 5. 双精度同样走模板(它不是整型)
    handle(3.14);
    d2x::check_eq(via_tmpl, 2, "double 走模板");

    d2x::wait();

    return 0;
}
