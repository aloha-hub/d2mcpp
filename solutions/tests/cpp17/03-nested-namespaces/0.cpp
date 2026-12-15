// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/03-nested-namespaces/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/03-nested-namespaces/0.cpp
//
// 教学要点:
//   1. `namespace a::b::c { }` 是 C++17 的一层写法, 等价于三层嵌套。
//   2. 作用域规则不变: 依然是 a::b::c::name, 只是定义时少了两层缩进。
//   3. 也可以用它给已有命名空间追加内容, 效果与旧写法一致。

import std;
import d2x;


namespace mcpp::detail::math {

    int square(int x) {
        return x * x;
    }

    struct Vec2 {
        int x;
        int y;
    };

}

namespace mcpp::extra {
    constexpr int answer = 42;
}

int main() {

    d2x::check_eq(mcpp::detail::math::square(7), 49, "square(7) == 49");

    mcpp::detail::math::Vec2 v { 3, 4 };
    d2x::check_eq(v.x + v.y, 7, "v.x + v.y == 7");

    using namespace mcpp::detail;
    d2x::check_eq(math::square(5), 25, "math::square(5) == 25");

    d2x::check_eq(mcpp::extra::answer, 42, "mcpp::extra::answer == 42");

    return 0;
}
