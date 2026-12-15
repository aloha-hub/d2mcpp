// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/02-inline-variables/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/02-inline-variables/0.cpp
//
// 教学要点:
//   1. `static inline const char* name = "d2mcpp";` 类内即完成定义, 无需类外再定义。
//   2. constexpr 静态成员隐含 inline, C++17 起同样免去类外定义。
//   3. 内联变量在程序中只有一个实体, 取地址可验证。

import std;
import d2x;


struct Config {
    static inline const char* name = "d2mcpp";

    static constexpr int version = 3;
};

int main() {

    d2x::check(std::string(Config::name) == "d2mcpp", "Config::name == \"d2mcpp\"");
    d2x::check_eq(Config::version, 3, "Config::version == 3");

    const auto* p1 = &Config::version;
    const auto* p2 = &Config::version;
    d2x::check(p1 == p2, "内联变量地址唯一");

    return 0;
}
