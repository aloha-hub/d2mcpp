// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/31-forwarding-failures/0.cpp
//
// Exercise/练习: cpp11 | 31 - forwarding failures | 完美转发失败的情形
//
// Tips/提示:
// - 花括号实参: 转发函数无法推导 `{1,2,3}`, 因为不是 `initializer_list` 形参 —— 先存成局部变量
// - `0` / `NULL` 作空指针: 会被推导成整数, 用 `nullptr`
// - 仅有声明的静态 const 整型成员: 按引用转发需要 ODR-use, 必须有类外定义
// - 重载函数名 / 模板名: 没有确定类型无法推导, 先转成明确类型的函数指针
// - 位域: 无法绑定非 const 引用, 先拷贝出来
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/utility/forward
//   - https://en.cppreference.com/w/cpp/language/parameter_pack
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/31-forwarding-failures.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker forwarding-failures
//

import std;
import d2x;


// 目标函数: 各种「完美转发要转发到」的地方
void take_vec(const std::vector<int>&) {}
void take_ptr(int*) {}
void take_size(std::size_t) {}
int  processVal(int v) { return v; }
int  processVal(int v, int p) { return v + p; }
void take_fn(int (*)(int)) {}

// 转发函数: 同时有一个参数包版本用于观察
template<typename T>
void fwd(T&& param) {
    (void)param;
}

struct S {
    static const std::size_t MinVals = 28;   // 仅有声明(C++17 起隐含 inline, 这里刻意用 C++11 语义)
};

struct IPv4Header {
    std::uint32_t version : 4,
                  IHL     : 4,
                  DSCP    : 6,
                  ECN     : 2,
                  totalLength : 16;
};

int main() {

    // 1. 花括号实参: 直接调用可以, 但转发函数推导不出来
    //    fwd({1, 2, 3});   // 编译错误: 无法从花括号推导 T
    std::vector<int> v = { 1, 2, 3 };
    fwd(v);                     // ok: 先落成具名变量再转发
    d2x::check_eq(v.size(), D2X_YOUR_ANSWER, "v 有几个元素?");

    // 2. 0 / NULL 作空指针: 会被推导成整数
    //    fwd(0) 推导出 T = int, 不是 int*
    static_assert(std::is_same_v<decltype(0), int>, "0 的类型是 int, 不是指针");
    int* null_ptr = nullptr;    // 正确做法
    fwd(null_ptr);
    d2x::check(null_ptr == nullptr, "nullptr 赋值给指针后仍为空");

    // 3. 仅有声明的静态 const 成员: 按引用转发需要定义
    //    fwd(S::MinVals);   // C++11 下链接错误(需要类外定义)
    //    正确做法: 拷贝一份, 转发副本
    auto minvals_copy = std::size_t(S::MinVals);
    fwd(minvals_copy);
    d2x::check_eq(minvals_copy, D2X_YOUR_ANSWER, "MinVals 的值是多少?");

    // 4. 重载函数名: 没有确定类型, 无法推导
    //    fwd(processVal);   // 编译错误: 无法确定是哪个重载
    int (*pf)(int) = processVal;    // 显式指定签名
    fwd(pf);
    d2x::check_eq(pf(5), 5, "pf(5) == 5");

    // 5. 位域: 无法绑定非 const 引用
    IPv4Header h {};
    h.totalLength = 1500;
    //    fwd(h.totalLength);   // 编译错误: 位域不能绑定引用
    auto len_copy = static_cast<std::uint16_t>(h.totalLength);   // 先拷贝
    fwd(len_copy);
    fwd(std::size_t(len_copy));
    d2x::check_eq(len_copy, D2X_YOUR_ANSWER, "totalLength 被设为多少?");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
