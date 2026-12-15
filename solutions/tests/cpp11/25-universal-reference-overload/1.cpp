// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/25-universal-reference-overload/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/25-universal-reference-overload/1.cpp
//
// 教学要点:
//   1. enable_if 条件是 !is_integral_v<decay_t<T>>: 要先用 decay 去掉引用与 cv。
//   2. 条件成立时模板参与重载, 否则替换失败、整个候选消失。
//   3. 于是整型(含 short)统一走非模板的 handle(int), 其余类型仍走完美转发模板。

import std;
import d2x;


int via_int  = 0;
int via_tmpl = 0;

template<typename T,
         std::enable_if_t<!std::is_integral_v<std::decay_t<T>>, int> = 0>
void handle(T&& v) {
    ++via_tmpl;
    (void)v;
}

void handle(int i) {
    ++via_int;
    (void)i;
}

int main() {

    handle(42);
    d2x::check_eq(via_int, 1, "int 走 handle(int)");
    d2x::check_eq(via_tmpl, 0, "int 不应走模板");

    int n = 7;
    handle(n);
    d2x::check_eq(via_int, 2, "左值 int 也走 handle(int)");

    handle(static_cast<short>(3));
    d2x::check_eq(via_int, 3, "short 现在走 int 版本");

    handle(std::string("hi"));
    d2x::check_eq(via_tmpl, 1, "字符串走模板");

    handle(3.14);
    d2x::check_eq(via_tmpl, 2, "double 走模板");

    return 0;
}
