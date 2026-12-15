<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./24-template-type-deduction.html
[English]: ../en/cpp11/24-template-type-deduction.html

# 模板类型推导 - template type deduction

模板类型推导是整个现代 C++ 类型系统的地基: `auto`、`decltype`、完美转发、SFINAE 全都建立在同一套规则上. 本章把规则讲透 —— 不讲规则就写不好后面任何一个特性

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/template_argument_deduction) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/24-template-type-deduction.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/24-template-type-deduction/0.cpp) |  |

**为什么要专门学它?**

- `auto` 的推导规则**就是**模板推导规则, 只差一个例外(花括号)
- 不懂推导规则就无法预判 `decltype`、`T&&`、`T&` 各自得到什么类型
- 大量「为什么我的代码推导出这个奇怪类型」的困惑, 根源都在这一章

**T 和 ParamType 是两个不同的东西**

```cpp
template<typename T>
void f(ParamType param);

f(expr);
```

编译器用 `expr` 同时推导两样东西: `T` 和 `ParamType`. 它们通常**不同**, 因为 `ParamType` 带有 `const` 和引用修饰:

```cpp
template<typename T>
void f(const T& param);

int x = 0;
f(x);      // T = int, 但 ParamType(param) = const int&
```

## 一、三种情景

### 情景一: ParamType 是指针或引用(但不是通用引用)

形如 `T&`、`const T&`、`T*`、`const T*`。规则:

1. 若实参类型是引用, **忽略引用部分**
2. 剩下的部分决定 `T`, 再与形参匹配

```cpp
template<typename T> void f(T& param);

int        x  = 27;
const int  cx = x;
const int& rx = cx;

f(x);    // T = int,       param = int&
f(cx);   // T = const int, param = const int&
f(rx);   // T = const int, param = const int&  ← 引用被忽略
```

注意第三个: `rx` 本身是引用, 但 `T` 仍被推成 `const int` —— **实参的引用被剥掉, 但 const 被保留**

### 情景二: ParamType 是通用引用(T&&)

形如 `T&&`。这是唯一「T 和 ParamType 都被推成引用」的情形:

- 实参是**左值** → `T` 推成 `T&`(左值引用)
- 实参是**右值** → 走情景一的规则(`T` 是非引用)

```cpp
template<typename T> void f(T&& param);

int x = 27;

f(x);    // x 是左值 → T = int&,  param = int&
f(27);   // 27 是右值 → T = int,   param = int&&
```

左值实参把 `T` 推成 `int&`, 于是 `T&&` 变成 `int& &&`, 靠**引用折叠**折成 `int&` —— 这就是通用引用能同时绑左右值的原因(详见 [完美转发](./20-perfect-forwarding.md))

### 情景三: ParamType 既不是指针也不是引用(按值)

形如 `T`。

1. 若实参是引用, 忽略引用
2. 忽略之后若还有 `const` / `volatile`, **一并丢弃**

```cpp
template<typename T> void f(T param);

const int cx = 27;
const int& rx = cx;

f(cx);   // T = int(不是 const int), param = int
f(rx);   // T = int
```

为什么能丢 `const`? 因为 `param` 是**独立的一份拷贝**, 原对象不能改不代表拷贝也不能改。注意: 只有**按值**才丢 cv 修饰 —— 若 `param` 是指向 const 的指针, 指针指向物的 const 依然保留:

```cpp
const char* const ptr = "hi";   // ptr 本身 const, 指向 const char
f(ptr);                          // T = const char*(指针自身 const 被丢, 指向物 const 保留)
```

### 数组实参

数组按值传参会**退化成指针**, 但传引用时能保留完整数组类型(带长度):

```cpp
const char name[] = "hello";    // const char[6]

template<typename T> void byval(T param);
template<typename T> void byref(T& param);

byval(name);   // T = const char*     ← 退化成指针
byref(name);   // T = const char[6]   ← 长度保留
```

利用这一点可以在编译期拿到数组长度:

```cpp
template<typename T, std::size_t N>
constexpr std::size_t array_size(T (&)[N]) noexcept {
    return N;
}

int keys[] = {1, 3, 5, 7};
int mapped[array_size(keys)];    // 长度 4
```

函数类型同理会退化成函数指针

## 二、auto 的推导: 几乎一样, 但有一个例外

`auto` 扮演模板里的 `T`, 变量的类型修饰符(`const`、`&`)扮演 `ParamType`。所以前面三种情景原封不动适用:

```cpp
auto x  = 27;         // 情景三 → int
const auto cx = x;    // → const int
const auto& rx = cx;  // 情景一 → const int&

auto&& u1 = x;        // 情景二 → int&   (左值)
auto&& u2 = 27;       // 情景二 → int&&  (右值)
```

数组与函数的退化规则同样适用。

### 唯一的例外: 花括号

**用花括号初始化 `auto` 时, 会推导成 `std::initializer_list`** —— 模板推导不会这样:

```cpp
auto x1 = 27;     // int
auto x2(27);      // int
auto x3 = {27};   // std::initializer_list<int>   ← 唯一分歧
auto x4{27};      // std::initializer_list<int>

auto x5 = {1, 2, 3.0};   // 错误: 元素类型不一致, 无法推导
```

对应的模板推导则直接失败:

```cpp
template<typename T> void f(T param);
f({11, 23, 9});   // 错误: 无法从花括号推导 T

template<typename T> void f(std::initializer_list<T>);
f({11, 23, 9});   // ok: T = int
```

这条规则在 C++14 的返回值推导和泛型 lambda 里**不适用**(那两处走模板规则):

```cpp
auto create() { return {1, 2, 3}; }   // 错误: 返回值不能用花括号推导

auto f = [](const auto& v) { return v; };
f({1, 2, 3});                          // 错误: 模板规则推导不出
```

## 三、真实案例 - STL 中的数组长度推导

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/array`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/array));`_EXPORT_STD` / `_Enforce_same` 为库内部宏

### std::array 的推导指引: 靠参数包数出长度

`std::array` 的 CTAD 推导指引(见 [CTAD](../cpp17/04-ctad.md))之所以能算出数组长度, 依赖的正是「参数包展开」与「类型一致检查」:

```cpp
// MSVC STL · stl/inc/array (有删节)
array(_First, _Rest...) -> array<typename _Enforce_same<_First, _Rest...>::type, 1 + sizeof...(_Rest)>;
```

这里的长度是 `1 + sizeof...(_Rest)`: 第一个参数 + 其余参数包的元素个数。它的正确性与本章「数组长度在编译期可算」是同一件事的两种表现 —— 前者靠 `&&` 引用保留长度, 后者靠参数包计数

> 小结: 模板类型推导的三条规则看似细节, 但它们是全部现代 C++ 泛型特性的共用地基. 记住一句话就够:**引用会被忽略, 通用引用特殊对待左值, 按值传参丢掉 cv**; 数组/函数只在引用下保留原貌

## 四、注意事项

### 想看推导结果?三个办法

| 手段 | 时机 | 特点 |
| --- | --- | --- |
| IDE 悬停 | 编辑时 | 直观, 但复杂类型常常显示不准 |
| 故意触发编译错误 | 编译期 | 最可靠: `template<typename T> class TD; TD<decltype(x)> t;` |
| `typeid(x).name()` | 运行期 | 可读性差, 且会**丢掉引用与 cv** |

第三种要特别小心: `typeid` 的参数会退化, 所以查不出 `const` 和引用

### 只有按值传参才丢 cv

这是最常被记反的一条。`const int*` 传给 `T` 得到 `const int*`(指向物 const 保留), 只有**顶层 const**(指针自身)被丢

### 通用引用的推导最反直觉

只有「`T&&` 且 T 被推导」才是通用引用。一旦是 `std::vector<T>&&`、`const T&&`、或非模板上下文, 就是纯右值引用, 规则完全不同

### 花括号这条例外会影响设计

正因为 `auto x{...}` 会得到 `initializer_list`, 很多代码规范建议: 用 `auto` 时统一写 `=`, 别用花括号 —— 避免不小心得到 `initializer_list`

### C++17 之后有变化

C++17 里 `auto x{1}` 的推导被修正为 `int`(不再是 `initializer_list`), 但 `auto x = {1}` 仍然是 `initializer_list`。写代码时留意标准版本

## 五、练习代码

### 练习代码主题

- 0 - [三种情景 — T& / T&& / 按值 的推导差异](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/24-template-type-deduction/0.cpp)
- 1 - [数组退化与 auto 例外 — 花括号只对 auto 特殊](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/24-template-type-deduction/1.cpp)

### 练习代码自动检测命令

<details>
<summary>还没有 d2x?点击展开获取方式</summary>

```bash
# 1. 安装 xlings(Linux / macOS)
curl -fsSL https://raw.githubusercontent.com/openxlings/xlings/main/tools/other/quick_install.sh | bash
# Windows PowerShell:
# irm https://raw.githubusercontent.com/openxlings/xlings/main/tools/other/quick_install.ps1 | iex

# 2. 安装 d2x 并拉取本教程
xlings install d2x -y
d2x install d2mcpp

# 3. 进入项目目录 & 运行检查命令
cd d2mcpp
```

</details>

```
d2x checker template-type-deduction
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++98(模板推导); C++11 为 `auto`/`decltype` 扩展; C++14 增加 `decltype(auto)`
> **后续优化**:
> - **C++11**:`auto`、`decltype` 复用这套规则, 见 [auto 和 decltype](./00-auto-and-decltype.md)
> - **C++14**:`decltype(auto)` 与函数返回类型推导, 见 [decltype(auto)](../cpp14/01-decltype-auto.md)
> - **C++17**:`auto x{1}` 推导修正为 `int`; 类模板实参推导(CTAD), 见 [CTAD](../cpp17/04-ctad.md)
> - **C++20**:约束简写(`Concept auto`)在推导阶段加入约束检查
>
> **教学提示**:本课练习以 c++23 编译, 因此 `auto x2{27}` 已是 `int`; 若要复现书中原文的旧行为, 需用 C++14 模式编译

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
