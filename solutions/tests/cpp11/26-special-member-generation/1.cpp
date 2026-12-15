// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/26-special-member-generation/1.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/26-special-member-generation/1.cpp
//
// 教学要点:
//   1. 用户声明析构 → 移动操作被抑制, std::move 静默退化为拷贝。
//   2. 显式 `= default` 四个特殊成员, 让移动与拷贝都真正可用。
//   3. 这是「需要析构又需要移动」的类型(std::vector 内部存储、RAII 包装等)的标准修复方式。

import std;
import d2x;


// 计数实际调用的构造操作，不依赖标准容器移动后的具体状态。
struct MoveProbe {
    static inline int copies = 0;
    static inline int moves = 0;
    MoveProbe() = default;
    MoveProbe(const MoveProbe&) { ++copies; }
    MoveProbe(MoveProbe&&) noexcept { ++moves; }
    MoveProbe& operator=(const MoveProbe&) = default;
    MoveProbe& operator=(MoveProbe&&) = default;
};

struct Table {
    std::map<int, std::string> values;
    MoveProbe probe;

    ~Table() {}
};

struct TableFixed {
    std::map<int, std::string> values;
    MoveProbe probe;

    ~TableFixed() {}
    TableFixed() = default;
    TableFixed(TableFixed&&) = default;
    TableFixed& operator=(TableFixed&&) = default;
    TableFixed(const TableFixed&) = default;
    TableFixed& operator=(const TableFixed&) = default;
};

int main() {

    MoveProbe::copies = MoveProbe::moves = 0;
    Table t1;
    t1.values[1] = std::string("a");

    Table t2 = std::move(t1);
    (void)t2;

    d2x::check(MoveProbe::copies == 1 && MoveProbe::moves == 0,
               "Table 的成员构造计数表明发生拷贝");

    MoveProbe::copies = MoveProbe::moves = 0;
    TableFixed f1;
    f1.values[1] = std::string("a");

    TableFixed f2 = std::move(f1);
    (void)f2;

    d2x::check(MoveProbe::moves == 1 && MoveProbe::copies == 0,
               "TableFixed 的成员构造计数表明发生移动");

    static_assert(std::is_copy_constructible_v<TableFixed>,
                  "TableFixed 仍然可拷贝");

    return 0;
}
