// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/42-auto-proxy-types/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/42-auto-proxy-types/0.cpp
//
// 教学要点:
//   1. std::vector<bool>::reference 是代理类, auto 会推导出它而不是 bool。
//   2. 代理若指向临时对象, 语句结束即悬垂 —— 这是 UB 的来源。
//   3. 显式类型初始化惯用法: auto x = static_cast<T>(expr);
//   4. 该惯用法也能表达「有意降精度 / 有意截断」。
//
// Exercise/练习: cpp11 | 42 - auto proxy types | 代理类与显式类型初始化
//
// Tips/提示:
// - `std::vector<bool>` 的 `operator[]` 不返回 `bool&`, 而是返回一个**代理类** `reference`
// - 代理类可以隐式转成 `bool`, 但 `auto` 会把代理类本身保留下来 —— 这就是坑
// - 若代理内部持有指向临时 vector 的指针, 那句语句结束时它就悬垂了
// - 解法: 显式类型初始化惯用法 `auto x = static_cast<bool>(expr);`
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/container/vector_bool/reference
//   - https://en.cppreference.com/w/cpp/language/auto
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/42-auto-proxy-types.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker auto-proxy-types
//

import std;
import d2x;


std::vector<bool> features() {
    return { false, false, false, false, false, true };   // 第 5 位是 true
}

int main() {

    // 1. 关键事实: 这里的类型不是 bool
    std::vector<bool> vb { false, true };

    auto proxy = vb[1];        // 代理类, 不是 bool
    bool real  = vb[1];        // 这才是 bool

    d2x::check(!std::is_same_v<decltype(proxy), bool>,
               "auto 推导出的类型不是 bool —— 它是代理类");
    d2x::check(std::is_same_v<decltype(real), bool>,
               "显式声明为 bool 时类型才是 bool");

    // 2. 危险场景: 代理指向已销毁的临时对象
    //    下面这行得到代理, 临时 vector 在这句结束时销毁 → 代理悬垂
    //    auto bad = features()[5];      // 未定义行为(此练习不执行它)

    // 3. 正确做法: 显式类型初始化惯用法
    auto high_priority = static_cast<bool>(features()[5]);
    d2x::check(high_priority, "high_priority 为 true");
    d2x::check(std::is_same_v<decltype(high_priority), bool>,
               "显式转换后 auto 推导为 bool");

    // 4. 同一个惯用法也用于「有意降低精度」的场合
    double precise = 3.141592653589793;
    auto approx = static_cast<float>(precise);
    d2x::check(std::is_same_v<decltype(approx), float>,
               "用 static_cast<float> 表明有意降精度");

    d2x::check(approx > 3.14f && approx < 3.15f, "float 版本仍接近 3.14");

    // 5. 以及「有意把浮点结果存成整数」
    double ratio = 0.5;
    std::vector<int> c(10);
    auto index = static_cast<int>(ratio * c.size());   // 明确表达截断意图
    d2x::check_eq(index, 5, "ratio * size = 5");

    return 0;
}
