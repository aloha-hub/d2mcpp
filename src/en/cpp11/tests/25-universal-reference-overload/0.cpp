// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/25-universal-reference-overload/0.cpp
//
// Exercise/练习: cpp11 | 25 - universal reference overload | 通用引用的重载陷阱
//
// Tips/提示:
// - `T&&` 是通用引用时, 对**任何**实参都是精确匹配, 因此几乎总是抢走本该给别的重载的调用
// - 左值 std::string 传给 `const std::string&` 需要一次限定转换(qualification conversion),
//   而传给 `T&&` 不需要 —— 模板胜出
// - 整型字面量能走非模板的 `int` 重载, 但 `short` 需要整型提升, 于是又被 `T&&` 精确匹配抢走
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/overload_resolution
//   - https://en.cppreference.com/w/cpp/language/reference#Forwarding_references
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/25-universal-reference-overload.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker universal-reference-overload
//

import std;
import d2x;


int via_string = 0;   // 命中了 const std::string& 版本
int via_int    = 0;   // 命中了 int 版本
int via_tmpl   = 0;   // 命中了通用引用模板

// 1. 通用引用版本: 对任何实参都是精确匹配
template<typename T>
void log_it(T&& v) {
    ++via_tmpl;
    (void)v;
}

// 2. 只接受字符串
void log_it(const std::string& s) {
    ++via_string;
    (void)s;
}

// 3. 只接受 int
void log_it(int i) {
    ++via_int;
    (void)i;
}

int main() {

    // 1. 陷阱一: 左值 std::string 也不会走 const string& 版本
    std::string msg = "a";
    log_it(msg);

    d2x::check_eq(via_string, 0, "const string& 版本被调用的次数");
    d2x::check_eq(via_tmpl, D2X_YOUR_ANSWER,
                  "左值 string 进了模板: 模板计数应该是几?");

    // 2. 整型字面量能走非模板的 int 版本(精确匹配, 无需转换)
    log_it(42);
    d2x::check_eq(via_int, 1, "int 字面量走到 int 版本");
    d2x::check_eq(via_tmpl, 1, "此时模板计数不变");

    // 3. 陷阱二: short 传给 int 需要整型提升, 于是又被模板精确匹配抢走
    log_it(static_cast<short>(7));
    d2x::check_eq(via_int, 1, "short 没有进 int 版本(int 计数不变)");
    d2x::check_eq(via_tmpl, D2X_YOUR_ANSWER,
                  "short 被模板抢走了: 此时模板计数应该是几?");

    // 4. 直接修复: 显式写成 int, 让实参本来就是 int 类型
    via_int = via_tmpl = 0;
    log_it(static_cast<int>(static_cast<short>(9)));
    d2x::check_eq(via_int, D2X_YOUR_ANSWER, "显式转成 int 后, int 计数应为几?");
    d2x::check_eq(via_tmpl, 0, "显式转成 int 后模板不应参与");

    // 5. 同类现象: 需要用户定义转换的类型也会被模板抢走
    via_int = via_tmpl = 0;
    struct Wrapper {
        operator int() const { return 1; }   // 可隐式转 int
    };

    log_it(Wrapper{});
    d2x::check_eq(via_int, 0, "Wrapper 没有走 int 版本(需要用户定义转换)");
    d2x::check_eq(via_tmpl, 1, "Wrapper 被模板精确匹配");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
