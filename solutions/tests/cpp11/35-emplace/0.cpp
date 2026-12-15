// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/35-emplace/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/35-emplace/0.cpp
//
// 教学要点:
//   1. push_back(临时对象) = 1 次构造 + 1 次移动。
//   2. emplace_back(构造参数) = 1 次构造 + 0 次移动。
//   3. emplace 接受的是构造参数, 因此能一次传多个实参。

import std;
import d2x;


struct Counted {
    static int constructions;
    static int moves;

    std::string s;
    explicit Counted(const char*) : s("built") { ++constructions; }
    explicit Counted(int n, char c) : s(static_cast<std::size_t>(n), c) { ++constructions; }
    Counted(const Counted& o) : s(o.s) { ++constructions; }
    Counted(Counted&& o) noexcept : s(std::move(o.s)) { ++moves; }
};

int Counted::constructions = 0;
int Counted::moves = 0;

int main() {

    Counted::constructions = Counted::moves = 0;
    {
        std::vector<Counted> v;
        v.reserve(4);
        v.push_back(Counted("xyzzy"));
    }
    d2x::check_eq(Counted::constructions, 1, "push_back: 1 次带参构造");
    d2x::check_eq(Counted::moves, 1, "push_back: 1 次移动");

    Counted::constructions = Counted::moves = 0;
    {
        std::vector<Counted> v;
        v.reserve(4);
        v.emplace_back("xyzzy");
    }
    d2x::check_eq(Counted::constructions, 1, "emplace_back: 1 次带参构造");
    d2x::check_eq(Counted::moves, 0, "emplace_back: 0 次移动");

    Counted::constructions = Counted::moves = 0;
    {
        std::vector<Counted> v;
        v.reserve(4);
        v.emplace_back(5, 'x');
    }
    d2x::check_eq(Counted::constructions, 1, "emplace_back(5,'x'): 1 次构造");

    std::vector<std::string> vs;
    vs.emplace_back(5, 'x');
    d2x::check_eq(vs.back().size(), 5u, "vs.back() 有 5 个字符");
    d2x::check(vs.back() == "xxxxx", "vs.back() == \"xxxxx\"");

    return 0;
}
