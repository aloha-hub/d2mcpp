// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/19-template-basics/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/19-template-basics/1.cpp
//
// 教学要点:
//   1. 全特化用 `template<>`, 为具体类型给专用实现。
//   2. 偏特化用 `template<typename T>`, 为一族类型给实现。
//   3. 匹配顺序: 全特化 > 偏特化 > 主模板。

import std;
import d2x;


template<typename T>
struct TypeName {
    static const char* name() { return "unknown"; }
};

template<>
struct TypeName<int> {
    static const char* name() { return "int"; }
};

template<>
struct TypeName<void> {
    static const char* name() { return "void"; }
};

template<typename T>
struct TypeName<T*> {
    static const char* name() { return "pointer"; }
};

template<typename T, std::size_t N>
struct TypeName<T[N]> {
    static const char* name() { return "array"; }
};

int main() {

    d2x::check(std::string(TypeName<int>::name()) == "int", "TypeName<int> == \"int\"");

    d2x::check(std::string(TypeName<double>::name()) == "unknown", "TypeName<double> == \"unknown\"");

    d2x::check(std::string(TypeName<int*>::name()) == "pointer", "TypeName<int*> == \"pointer\"");
    d2x::check(std::string(TypeName<double*>::name()) == "pointer", "TypeName<double*> == \"pointer\"");

    d2x::check(std::string(TypeName<int[3]>::name()) == "array", "TypeName<int[3]> == \"array\"");

    d2x::check(std::string(TypeName<char*>::name()) == "pointer", "TypeName<char*> == \"pointer\"");

    d2x::check(std::string(TypeName<void>::name()) == "void", "TypeName<void> == \"void\"");

    return 0;
}
