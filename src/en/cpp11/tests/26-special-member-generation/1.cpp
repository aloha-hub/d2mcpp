// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/26-special-member-generation/1.cpp
//
// Exercise/练习: cpp11 | 26 - special member generation | 用 =default 恢复被抑制的操作
//
// Tips/提示:
// - 需要析构(打日志/释放资源)又要保持可移动, 就把移动操作显式 `= default`
// - 声明移动会抑制拷贝, 所以若还需要拷贝, 也要显式 `= default`
// - 多态基类几乎总有虚析构, 于是它默认不可移动 —— 这是标准库容器里挪动基类对象会悄悄拷贝的原因
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/move_constructor#Implicitly-declared_move_constructor
//   - https://en.cppreference.com/w/cpp/language/default_constructor
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/26-special-member-generation.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker special-member-generation-1
//

import std;
import d2x;


// 1. 只声明了析构 —— 移动被抑制, std::move 会退化成拷贝
struct Table {
    std::map<int, std::string> values;

    ~Table() {}          // 析构里有「打日志」之类的事
};

// 2. 补齐 =default, 让移动与拷贝都真正可用
struct TableFixed {
    std::map<int, std::string> values;

    ~TableFixed() {}                            // 析构仍需保留
    TableFixed() = default;
    D2X_YOUR_ANSWER                             // 提示: 补齐移动构造
    TableFixed& operator=(TableFixed&&) = default;   // 移动赋值
    TableFixed(const TableFixed&) = default;         // 拷贝构造
    TableFixed& operator=(const TableFixed&) = default;  // 拷贝赋值
};

int main() {

    // 1. 未修复版: 移动请求实际走拷贝, 源对象完好
    Table t1;
    t1.values[1] = std::string("a");

    Table t2 = std::move(t1);
    (void)t2;

    d2x::check(!t1.values.empty(),
               "Table 被 move 后源对象仍非空 —— 退化成拷贝了");

    // 2. 修复版: 真正的移动, 源对象被掏空
    TableFixed f1;
    f1.values[1] = std::string("a");

    TableFixed f2 = std::move(f1);
    (void)f2;

    d2x::check(f1.values.empty(),
               "TableFixed 被 move 后源对象被掏空 —— 这次是真的移动");

    // 3. 确认修复版仍然可拷贝
    static_assert(std::is_copy_constructible_v<TableFixed>,
                  "TableFixed 仍然可拷贝");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
