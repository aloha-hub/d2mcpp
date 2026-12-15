// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/31-forwarding-failures/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/31-forwarding-failures/0.cpp
//
// 教学要点:
//   1. 花括号 → 先存成具名 variable 再转发。
//   2. 0/NULL → 用 nullptr。
//   3. 仅有声明的 static const 成员 → 拷贝一份再转发。
//   4. 重载/模板函数名 → 先转成确定签名的函数指针。
//   5. 位域 → 先拷贝出来再转发。

import std;
import d2x;


void take_vec(const std::vector<int>&) {}
void take_ptr(int*) {}
void take_size(std::size_t) {}
int  processVal(int v) { return v; }
int  processVal(int v, int p) { return v + p; }
void take_fn(int (*)(int)) {}

template<typename T>
void fwd(T&& param) {
    (void)param;
}

struct S {
    static const std::size_t MinVals = 28;
};

struct IPv4Header {
    std::uint32_t version : 4,
                  IHL     : 4,
                  DSCP    : 6,
                  ECN     : 2,
                  totalLength : 16;
};

int main() {

    std::vector<int> v = { 1, 2, 3 };
    fwd(v);
    d2x::check_eq(v.size(), 3u, "v 有 3 个元素");

    static_assert(std::is_same_v<decltype(0), int>, "0 的类型是 int, 不是指针");
    int* null_ptr = nullptr;
    fwd(null_ptr);
    d2x::check(null_ptr == nullptr, "nullptr 赋值给指针后仍为空");

    auto minvals_copy = std::size_t(S::MinVals);
    fwd(minvals_copy);
    d2x::check_eq(minvals_copy, 28u, "MinVals 是 28");

    int (*pf)(int) = processVal;
    fwd(pf);
    d2x::check_eq(pf(5), 5, "pf(5) == 5");

    IPv4Header h {};
    h.totalLength = 1500;
    auto len_copy = static_cast<std::uint16_t>(h.totalLength);
    fwd(len_copy);
    fwd(std::size_t(len_copy));
    d2x::check_eq(len_copy, 1500, "totalLength 被设为 1500");

    return 0;
}
