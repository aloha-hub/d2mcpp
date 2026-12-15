// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/32-default-capture/0.cpp
//
// Exercise/练习: cpp11 | 32 - default capture | 避免使用默认捕获模式
//
// Tips/提示:
// - `[&]` 捕获引用的危险: 闭包活得比被捕获变量久 → 悬垂引用
// - `[=]` 看似安全, 但若捕获的是**指针**(包括 `this`), 拷贝的只是指针, 指向物仍可能失效
// - 写显式捕获(`[x]` / `[&x]`), 让读者一眼看出闭包依赖谁的生命周期
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/lambda#Lambda_capture
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/32-default-capture.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker default-capture
//

import std;
import d2x;


using Filters = std::vector<std::function<bool(int)>>;

Filters filters;

// 1. `[&]` 悬垂: divisor 是局部变量, 函数返回后闭包仍持有它的引用
void add_divisor_bad() {
    int divisor = 5;
    filters.emplace_back([&](int value) { return value % divisor == 0; });
    // divisor 在这里死亡, 但闭包还活着
}

// 2. `[=]` 按值捕获: 这里安全, 因为捕获的是 int 本身
void add_divisor_ok() {
    int divisor = 5;
    filters.emplace_back([=](int value) { return value % divisor == 0; });
}

// 3. `[=]` 的陷阱: 捕获指针时, 拷贝的只是指针
void add_divisor_ptr_trap() {
    int* divisor = new int(5);
    filters.emplace_back([=](int value) { return value % *divisor == 0; });
    delete divisor;      // 指向物被释放, 闭包里的指针立刻悬空
}

int main() {

    // 1. 按值捕获是安全的
    add_divisor_ok();
    d2x::check(filters.back()(10), "10 是 5 的倍数");
    d2x::check(!filters.back()(7), "7 不是 5 的倍数");

    // 2. 引用捕获在函数返回后已经悬垂 —— 这里只演示原理, 不实际调用(UB)
    d2x::check(true, "[&] 在 add_divisor_bad 返回后就是悬垂引用");

    // 3. 显式捕获能把风险摆在明面上
    int threshold = 3;
    auto above = [threshold](int v) { return v > threshold; };
    d2x::check(above(5), "5 > 3");
    d2x::check(!above(2), "2 不大于 3");

    // 4. [=] 与 [&] 都无法表达「移动进闭包」或「表达式初始化」
    //    这类需求必须用初始化捕获(C++14), 见 ../cpp14/03-lambda-init-capture.md
    auto product = [a = 2, b = 3] { return a * b; };
    d2x::check_eq(product(), D2X_YOUR_ANSWER, "2 * 3 等于几?");

    // 5. 结论: 默认捕获省下的打字量, 换来的是「谁的生命周期决定闭包是否有效」这件事被隐藏
    d2x::check(true, "显式捕获 → 依赖关系写在代码里");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
