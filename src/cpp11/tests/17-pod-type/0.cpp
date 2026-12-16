// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp11/tests/17-pod-type/0.cpp
//
// Exercise/练习: cpp11 | 17 - POD Type | 基本类型性质判断
//
// Tips/提示:
//  - 使用 std::is_pod / std::is_trivial / std::is_standard_layout 判断类型性质
//  - 对比不同结构体定义对 POD 条件的影响
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/named_req/PODType
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/17-pod-type.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker pod-type

import std;
import d2x;


struct A {
    int x;
    double y;
};

struct B {
    A a;
    int z;
};

struct C {
    virtual void foo();
    int x;
};

struct D {
    int x;
private:
    int y;
};

int main() {
    // TODO: 使用 static_assert 判断 A/B/C/D 是否是 POD 类型
    static_assert(std::is_trivial_v<A> && std::is_standard_layout_v<A>, "A 应该是 POD");
    static_assert(std::is_trivial_v<B> && std::is_standard_layout_v<B>, "B 应该是 POD");
    // 2. 判断 C/D 是否不是 POD
    static_assert(!(std::is_trivial_v<C> && std::is_standard_layout_v<C>), "C 不应该是 POD");
    static_assert(!(std::is_trivial_v<D> && std::is_standard_layout_v<D>), "D 不应该是 POD");
    // 3. 判断 A 是否是 trivial /standard_layout 类型，将结果写入 ok
    bool ok = std::is_trivial<A>::value && std::is_standard_layout<A>::value;
    d2x::check(ok, "ok");

    // 4. 判断 B 是否是 trivial /standard_layout 类型，将结果写入 ok
    ok = std::is_trivial_v<B> && std::is_standard_layout_v<B>;
    d2x::check(ok, "ok");

    // 5. 判断 C 是否是 trivial 类型，将结果写入 ok
    ok = std::is_trivial_v<C>;
    d2x::check(!ok, "ok");

    // 6. 判断 D 是否不是 standard_layout 类型，将结果写入 ok
    ok = std::is_standard_layout_v<D>;
    d2x::check(!ok, "!ok");

}
