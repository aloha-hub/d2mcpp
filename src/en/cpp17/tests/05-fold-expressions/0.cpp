// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/05-fold-expressions/0.cpp
//
// Exercise/练习: cpp17 | 05 - fold expressions | 折叠表达式
//
// Tips/提示:
// - `(pack op ...)` 是一元右折叠, `(... op pack)` 是一元左折叠
// - `(init op ... op pack)` 是二元折叠, 提供初始值时才能处理空包
// - 常用恒等元: `+`→0, `*`→1, `&&`→true, `||`→false, `,`→void()
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/fold
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/05-fold-expressions.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker fold-expressions
//

import std;
import d2x;


template<typename... Ts>
auto sum(Ts... xs) {
    return (D2X_YOUR_ANSWER);          // 提示: 二元折叠, 用 0 作为空包的初值
}

template<typename... Ts>
bool all_positive(Ts... xs) {
    return ((xs > 0) && ...);          // 一元右折叠
}

int main() {

    // 1. 求和: 任意个数、任意可相加类型
    d2x::check_eq(sum(1, 2, 3), 6, "sum(1,2,3) == 6");
    d2x::check_eq(sum(1.5, 2.5), 4.0, "sum(1.5,2.5) == 4.0");
    d2x::check_eq(sum(), 0, "sum() == 0");

    // 2. 全部为正: 一元折叠
    d2x::check(all_positive(1, 2, 3), "all_positive(1,2,3)");
    d2x::check(!all_positive(1, -2, 3), "!all_positive(1,-2,3)");

    // 3. 逗号折叠: 依次打印, 结果类型是 void
    std::vector<int> printed;
    auto record = [&printed](auto x) { printed.push_back(static_cast<int>(x)); };
    (record(1), record(2), record(3));
    d2x::check_eq(printed.size(), 3u, "printed.size() == 3");

    // 4. 用折叠把参数包塞进 vector
    std::vector<int> v;
    auto push_all = [&v](auto... xs) { (v.push_back(static_cast<int>(xs)), ...); };
    push_all(10, 20, 30);
    d2x::check_eq(v.size(), 3u, "v.size() == 3");
    d2x::check_eq(v[2], 30, "v[2] == 30");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
