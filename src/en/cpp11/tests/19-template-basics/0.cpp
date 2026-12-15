// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/19-template-basics/0.cpp
//
// Exercise/练习: cpp11 | 19 - template basics | 函数模板与类模板
//
// Tips/提示:
// - `template<typename T>` 让一份代码对多种类型生效, 编译器按实参实例化
// - 函数模板可以靠实参推导 T; 类模板必须显式写 `Box<int>`
// - 同一个模板对不同类型的实例化是**不同的类型**, 互不兼容
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/language/function_template
//   - https://en.cppreference.com/w/cpp/language/class_template
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/19-template-basics.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker template-basics
//

import std;
import d2x;


// 1. 函数模板: 比较两个值, 返回较大者
template<typename T>
T max_of(T a, T b) {
    return a > b ? a : b;
}

// 2. 类模板: 一个能存任意类型的盒子
template<typename T>
class Box {
    T value_;
public:
    explicit Box(T v) : value_(v) {}

    T get() const { return value_; }

    void set(T v) { value_ = v; }
};

int main() {

    // 1. 函数模板: T 由实参推导
    d2x::check_eq(max_of(3, 7), 7, "max_of(3, 7) == 7");
    d2x::check(max_of(2.5, 1.5) == 2.5, "max_of(2.5, 1.5) == 2.5");

    // 2. 类模板: 必须显式给出 T
    Box<int> bi { 42 };
    d2x::check_eq(bi.get(), 42, "bi.get() == 42");

    D2X_YOUR_ANSWER bs { std::string("hello") };   // 提示: 装字符串的盒子, T 该写什么?
    d2x::check(bs.get() == "hello", "bs.get() == \"hello\"");

    // 3. 不同实例化是不同类型
    d2x::check(!std::is_same_v<Box<int>, Box<double>>, "Box<int> 与 Box<double> 不同");

    // 4. 同一个类模板可以有多个模板参数
    d2x::check(std::is_same_v<std::pair<int, double>, std::pair<int, double>>, "pair 两个参数");

    // 5. 模板参数默认值
    std::vector<int> v;    // 用默认分配器
    v.push_back(1);
    d2x::check_eq(v.size(), 1u, "v.size() == 1");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
