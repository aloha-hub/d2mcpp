// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/29-const-iterator/0.cpp
//
// Exercise/练习: cpp11 | 29 - const_iterator | 优先使用 const_iterator
//
// Tips/提示:
// - C++11 起, 非 const 容器也有 `cbegin()` / `cend()` 直接产出 const_iterator
// - C++11 起, `insert` / `erase` 接受 const_iterator, 不再需要来回转换
// - 只读就用 const_iterator: 它能在编译期挡住「不小心修改元素」的错误
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/iterator
//   - https://en.cppreference.com/w/cpp/container/vector/cbegin
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/29-const-iterator.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker const-iterator
//

import std;
import d2x;


int main() {

    std::vector<int> values { 1983, 2003, 2011 };

    // 1. 用 cbegin/cend 拿到 const_iterator, 做只读查找
    auto it = std::find(values.D2X_YOUR_ANSWER, values.cend(), 2003);
    // 提示: 想拿到 const_iterator 应该用哪个成员函数?

    d2x::check(it != values.cend(), "找到了 2003");
    d2x::check_eq(*it, 2003, "*it == 2003");

    // 2. const_iterator 不能用来修改元素(取消下一行的注释会编译失败)
    //    *it = 9999;

    // 3. C++11 起 insert 也接受 const_iterator —— 不需要转成 iterator
    values.insert(it, 1998);

    d2x::check_eq(values.size(), 4u, "插入后 size == 4");
    d2x::check_eq(values[1], 1998, "values[1] == 1998");
    d2x::check_eq(values[2], 2003, "values[2] == 2003");

    // 4. 类型层面确认: decltype 是 const_iterator
    static_assert(std::is_same_v<decltype(values.cbegin()), std::vector<int>::const_iterator>,
                  "cbegin() 返回 const_iterator");

    // 5. 泛型代码里用非成员 cbegin/cend 更通用(也能处理原生数组)
    int arr[] { 1, 2, 3 };
    auto ait = std::find(std::cbegin(arr), std::cend(arr), 2);
    d2x::check_eq(*ait, 2, "数组也能用非成员 cbegin/cend");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
