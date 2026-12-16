<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./28-list-init-pitfalls.html
[English]: ../en/cpp11/28-list-init-pitfalls.html

# 列表初始化的陷阱 - () vs {}

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

列表初始化看起来只是「换了个括号」, 但它改变了**重载决议的优先级**: 只要类里有 `std::initializer_list` 构造函数, 大括号就会强力优先选它. 这条规则造成的 bug 极其隐蔽, 而且连标准库自己都踩过

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/list_initialization) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/28-list-init-pitfalls.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/28-list-init-pitfalls/0.cpp) |  |

**三条容易踩的规则**

| 现象 | 原因 |
| --- | --- |
| `vector<int> v{10, 20}` 只有 2 个元素 | `initializer_list` 构造函数被优先选中 |
| `int x{3.14}` 编译错误 | 花括号禁止窄化转换 |
| `Object obj();` 声明的是函数 | 最令人烦恼的解析(Most Vexing Parse) |

**和 `()` 的核心差别**

- `()` —— 允许窄化, 走普通的构造函数重载
- `{}` —— 禁止窄化, 且 `initializer_list` 构造函数有**绝对优先权**

## 一、initializer_list 构造函数的优先权

### 一个例子看清差别

<!-- cpp-check: std=c++11 headers=initializer_list mode=run -->
```cpp
class Widget {
    int count_;
public:
    Widget(int n) : count_(n) {}                                    // 一个数量
    Widget(std::initializer_list<int> l) : count_(l.size()) {}      // 一组值

    int count() const { return count_; }
};

Widget w1(10);      // count == 10  —— 走普通构造
Widget w2{10};      // count == 1   —— 走 initializer_list!
Widget w3{10, 20};  // count == 2   —— 走 initializer_list
```
<!-- cpp-check-after:
int main() { Widget empty{}; return w1.count() != 10 || w2.count() != 1 || w3.count() != 2 || empty.count() != 0; }
-->

`w2{10}` 最反直觉: 明明只有一个值, 却走了 `initializer_list` 版本, 于是 `count` 变成了「元素个数」= 1, 而不是 10

### 标准库容器的著名陷阱

```cpp
std::vector<int> v1(10, 20);   // 10 个元素, 每个都是 20
std::vector<int> v2{10, 20};   // 2 个元素: 10 和 20
```

这两行看起来「只是括号不同」, 语义却完全不同。`v1(10, 20)` 走的是「(数量, 值)」构造函数; `v2{10, 20}` 走的是 `initializer_list`, 于是变成两个元素

想要「10 个 20」就必须用圆括号 —— 这是 `vector` 的 API 设计决定的

### 空花括号是个例外

```cpp
Widget w4{};    // 本例没有默认构造，走空 initializer_list，count == 0
std::vector<int> v{};   // 空 vector, 不是「一个元素 0」
```

非聚合类有默认构造函数时，空列表按相应规则使用默认构造；本例 Widget 没有默认构造，空 initializer_list 构造仍可被选中。这一点与「有内容的花括号」行为不同, 值得记住

## 二、窄化保护

花括号会**禁止**会丢信息的隐式转换:

```cpp
int a = 3.14;    // ok(但丢精度, 通常有警告)
int b(3.14);     // ok(同上)

int c = {3.14};  // 错误: 窄化
int d{3.14};     // 错误: 窄化
```

涉及的窄化包括: 浮点 → 整型、宽的整型 → 窄的整型、整型 → 浮点(若精度不够)、以及不满足常量表达式范围例外的 double → float；浮点常量的该例外不要求完全精确表示

```cpp
int  i{1000};
char ch{i};      // 错误: 1000 放不进 char

double dd{1.0};
float  f{dd};    // 错误：dd 不是常量表达式，即使值为 1.0 也属于列表窄化
```

这条规则是花括号最大的**优点** —— 它把「悄悄丢精度」变成了编译错误

## 三、最令人烦恼的解析

### `Type obj();` 是函数声明

```cpp
struct Object {
    Object() { std::cout << "constructed\n"; }
};

Object obj1;      // 定义对象, 调用默认构造
Object obj2();    // 声明了一个返回 Object 的函数! 什么都没构造
```

`obj2` 那一行完全合法, 它声明了一个**函数** `obj2`, 返回 `Object`, 无参数。因此不会有任何构造发生

### 用花括号解决

```cpp
Object obj3{};    // 明确: 定义对象, 调用默认构造
```

这是「统一初始化」语法最有价值的用途之一 —— 它让「定义对象」与「声明函数」在语法上不再混淆

## 四、真实案例 - STL 中的 initializer_list 优先

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector));`_CONSTEXPR20` / `_STD` 等为库内部宏

### vector 的 initializer_list 构造

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 vector(initializer_list<_Ty> _Ilist, const _Alloc& _Al = _Alloc())
    : _Mypair(_One_then_variadic_args_t{}, _Al) {
    _Construct_n(_Ilist.size(), _Ilist.begin());
}
```

这个构造函数的语义就是「把列表里的每个元素都放进去」, 所以 `_Construct_n(_Ilist.size(), ...)` 用 `_Ilist.size()` 作为元素个数 —— 于是 `vector{10, 20}` 的 `size()` 是 2, 而不是 10。这与 `vector(size_type n, const T& v)` 那个「(数量, 值)」版本形成直接竞争, 而花括号下前者胜出

### 为什么标准库不「修好」它

它是被标准写死的重载决议结果。N3922 对 auto 的推导作了缺陷修正，现代实现通常也追溯应用到旧模式(`auto x{1}` 变为 `int`), 但**容器花括号的语义没有改** —— 因为改了会破坏现有代码

> 小结: 记住一句话就够 —— **构造「一组值」用花括号, 构造「一个带数量的容器」用圆括号**。如果拿不准, 就显式写出类型或加注释

## 五、注意事项

### 用 () 还是 {}?

| 意图 | 写法 |
| --- | --- |
| 一组初始值 | `{}` |
| 数量 + 值 | `()` |
| 默认构造(避免函数声明) | `{}` |
| 需要窄化转换(有意为之) | `()` + 显式转换 |

### auto 与花括号也有历史变化

```cpp
auto x = {1};   // std::initializer_list<int>
auto y{1};      // C++14: initializer_list<int>; C++17 起: int
```

N3922 修正了 auto y{1}，现代实现通常追溯应用到旧模式, 但 `auto x = {1}` 不变。因此写 `auto` 时建议统一用 `=`

### 花括号里不能有不同类型的元素

```cpp
auto x = {1, 2, 3.0};   // 错误: 无法推导出统一的元素类型
```

`initializer_list` 要求所有元素同类型。混类型时会推导失败

### initializer_list 的构造优先级高于一切都

即使你的普通构造函数看起来「更匹配」, `initializer_list` 版本也会赢:

```cpp
Widget(int, int);                    // 看起来 {10, 20} 应该走这个
Widget(std::initializer_list<int>);  // 但实际走这个
```

想强制走普通构造, 只能用圆括号

### 空 initializer_list 会被优先选

```cpp
Widget w{};        // 对本章 Widget：空 initializer_list；若另有默认构造，需按空列表规则分析
Widget w({});      // 明确传一个空的 initializer_list
```

本章 Widget 没有默认构造，两者都可调用空 initializer_list 构造；不要省略默认构造是否存在这个前提

## 六、练习代码

### 练习代码主题

- 0 - [() 与 {} 的差异 — initializer_list 优先 / 容器陷阱](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/28-list-init-pitfalls/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker list-init-pitfalls
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:列表初始化与 `std::initializer_list` 为 C++11
> **后续优化**:
> - **C++14**:聚合初始化放宽, 带 NSDMI 的类型仍是聚合
> - **N3922 缺陷修正**：auto x{1} 推导为 int，通常追溯旧模式；**C++17** 扩展了聚合初始化
> - **C++20**:指定初始化器 `{ .x = 1 }`, 可以跳过中间成员, 见 [聚合与 NSDMI](../cpp17/07-nsdmi-aggregate.md)
>
> **教学提示**:本课与 [列表初始化](./09-list-initialization.md) 互补 —— 那章讲「怎么用」, 这章讲「什么时候会坑你」

## 七、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
