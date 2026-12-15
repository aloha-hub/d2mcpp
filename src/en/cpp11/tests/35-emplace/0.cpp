// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/35-emplace/0.cpp
//
// Exercise/练习: cpp11 | 35 - emplace | 优先使用 emplace 而非 insert
//
// Tips/提示:
// - `push_back(value)` 接受**已构造的对象**; `emplace_back(args...)` 接受**构造参数**
// - 于是 `v.push_back("xyzzy")` 会先构造临时 `std::string`, 再移动进容器
// - `v.emplace_back("xyzzy")` 直接在容器内存里构造, 省掉临时对象
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/container/vector/emplace_back
//   - https://en.cppreference.com/w/cpp/container/vector/push_back
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/35-emplace.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker emplace
//

import std;
import d2x;


struct Counted {
    static int constructions;   // 带参构造
    static int moves;           // 移动构造

    std::string s;
    explicit Counted(const char*) : s("built") { ++constructions; }
    explicit Counted(int n, char c) : s(static_cast<std::size_t>(n), c) { ++constructions; }
    Counted(const Counted& o) : s(o.s) { ++constructions; }
    Counted(Counted&& o) noexcept : s(std::move(o.s)) { ++moves; }
};

int Counted::constructions = 0;
int Counted::moves = 0;

int main() {

    // 1. push_back 接受已构造对象: 会先造临时对象, 再移动进容器
    Counted::constructions = Counted::moves = 0;
    {
        std::vector<Counted> v;
        v.reserve(4);                       // 排除扩容干扰
        v.push_back(Counted("xyzzy"));      // 临时对象 + 移动
    }
    d2x::check_eq(Counted::constructions, 1, "push_back: 1 次带参构造");
    d2x::check_eq(Counted::moves, D2X_YOUR_ANSWER,
                  "push_back 之后还有几次移动? (把临时对象搬进容器)");

    // 2. emplace_back 接受构造参数: 直接在容器里构造, 没有临时对象
    Counted::constructions = Counted::moves = 0;
    {
        std::vector<Counted> v;
        v.reserve(4);
        v.emplace_back("xyzzy");            // 直接在容器内存里构造
    }
    d2x::check_eq(Counted::constructions, 1, "emplace_back: 1 次带参构造");
    d2x::check_eq(Counted::moves, D2X_YOUR_ANSWER,
                  "emplace_back 之后有几次移动?");

    // 3. 多参数构造: emplace 能直接把参数转发给构造函数
    Counted::constructions = Counted::moves = 0;
    {
        std::vector<Counted> v;
        v.reserve(4);
        v.emplace_back(5, 'x');             // 直接调用 Counted(int, char)
    }
    d2x::check_eq(Counted::constructions, 1, "emplace_back(5,'x'): 1 次构造");

    // 4. 关键差别: emplace 的参数是「构造参数」而不是「对象」
    std::vector<std::string> vs;
    vs.emplace_back(5, 'x');                // 构造 5 个 'x' 的字符串
    d2x::check_eq(vs.back().size(), 5u, "vs.back() 有 5 个字符");
    d2x::check(vs.back() == "xxxxx", "vs.back() == \"xxxxx\"");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
