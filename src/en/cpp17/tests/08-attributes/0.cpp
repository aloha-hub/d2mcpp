// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp17/tests/08-attributes/0.cpp
//
// Exercise/练习: cpp17 | 08 - attributes | 标准属性
//
// Tips/提示:
// - `[[fallthrough]]` 表示 switch 的贯穿是**故意的**
// - 不写 `[[fallthrough]]` 而让执行贯穿到下一个 case, 只是警告; 但若本意就是贯穿,
//   少写它同样不会生效 —— 因为贯穿需要「真的落到下一个 case」, 而不是被 break 掉
// - `[[nodiscard]]` / `[[maybe_unused]]` 只影响编译期告警, 不改变运行结果
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/attributes
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/08-attributes.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker attributes
//

import std;
import d2x;


// 返回值不应该被忽略: 忽略时编译器给出告警
[[nodiscard]] int compute(int x) {
    return x * 2;
}

int main() {

    // 0. [[nodiscard]]: 正常使用
    int r = compute(21);
    d2x::check_eq(r, 42, "r == 42");

    // 1. [[maybe_unused]]: 明确表示某个变量是有意不用的
    [[maybe_unused]] int debug_only = r * 2;

    d2x::check_eq(debug_only, 84, "debug_only == 84");

    // 2. [[fallthrough]]: 42 命中第一个 case 后, 应继续执行下一个 case
    //    把 D2X_YOUR_ANSWER 换成正确的属性语句, 让控制流真正贯穿
    int count = 0;
    switch (r) {
        case 42:
            count += 1;
            D2X_YOUR_ANSWER      // 提示: 这里是「明确表示贯穿」的那条语句
        case 0:
            count += 10;
            break;
        default:
            break;
    }
    d2x::check_eq(count, 11, "count == 11");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
