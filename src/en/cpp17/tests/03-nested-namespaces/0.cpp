// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/03-nested-namespaces/0.cpp
//
// Exercise/练习: cpp17 | 03 - nested namespaces | 嵌套命名空间定义
//
// Tips/提示:
// - C++17 起可以写 `namespace a::b::c { ... }`, 等价于三层嵌套的 namespace
// - 减少右花括号和缩进层级, 定义深层命名空间时代码更平
// - 用法上仍是 `a::b::c::name`, 作用域规则完全不变
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/namespace
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/03-nested-namespaces.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker nested-namespaces
//

import std;
import d2x;


// 用 C++17 的嵌套写法定义三层命名空间.
// 等价于 namespace mcpp { namespace detail { namespace math { ... } } }
namespace mcpp::detail::math {

    int square(int x) {
        return x * x;
    }

    struct Vec2 {
        int x;
        int y;
    };

}

int main() {

    // 1. 调用深层命名空间里的函数
    d2x::check_eq(mcpp::detail::math::square(7), 49, "square(7) == 49");

    // 2. 使用深层命名空间里的类型
    mcpp::detail::math::Vec2 v { 3, 4 };
    d2x::check_eq(v.x + v.y, 7, "v.x + v.y == 7");

    // 3. 带 using 之后可以省略前缀
    using namespace mcpp::detail;
    d2x::check_eq(math::square(5), 25, "math::square(5) == 25");

    // 4. 用别的写法在已有嵌套命名空间里追加内容 —— 效果等价
    D2X_YOUR_ANSWER mcpp::extra {
        constexpr int answer = 42;
    }
    d2x::check_eq(mcpp::extra::answer, 42, "mcpp::extra::answer == 42");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
