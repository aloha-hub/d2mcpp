// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/25-universal-reference-overload/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/25-universal-reference-overload/0.cpp
//
// 教学要点:
//   1. T&& 对任何实参都是精确匹配; const std::string& 需要限定转换 —— 模板胜出。
//   2. int 字面量能走非模板 int 重载(精确匹配, 且非模板优先)。
//   3. short → int 是整型提升, 于是 short 又被 T&& 精确匹配抢走。
//   4. 显式 static_cast<int> 让实参本来就是 int, 重载决议随之改变。
//   5. 需要用户定义转换的类型同样被模板抢走。

import std;
import d2x;


int via_string = 0;
int via_int    = 0;
int via_tmpl   = 0;

template<typename T>
void log_it(T&& v) {
    ++via_tmpl;
    (void)v;
}

void log_it(const std::string& s) {
    ++via_string;
    (void)s;
}

void log_it(int i) {
    ++via_int;
    (void)i;
}

int main() {

    std::string msg = "a";
    log_it(msg);

    d2x::check_eq(via_string, 0, "const string& 版本没有被调用");
    d2x::check_eq(via_tmpl, 1, "左值 string 被模板精确匹配抢走");

    log_it(42);
    d2x::check_eq(via_int, 1, "int 字面量走到 int 版本");
    d2x::check_eq(via_tmpl, 1, "此时模板计数不变");

    log_it(static_cast<short>(7));
    d2x::check_eq(via_int, 1, "short 没有进 int 版本(int 计数不变)");
    d2x::check_eq(via_tmpl, 2, "short 被模板抢走");

    via_int = via_tmpl = 0;
    log_it(static_cast<int>(static_cast<short>(9)));
    d2x::check_eq(via_int, 1, "显式转成 int 后走 int 版本");
    d2x::check_eq(via_tmpl, 0, "显式转成 int 后模板不参与");

    via_int = via_tmpl = 0;
    struct Wrapper {
        operator int() const { return 1; }
    };

    log_it(Wrapper{});
    d2x::check_eq(via_int, 0, "Wrapper 没有走 int 版本(需要用户定义转换)");
    d2x::check_eq(via_tmpl, 1, "Wrapper 被模板精确匹配");

    return 0;
}
