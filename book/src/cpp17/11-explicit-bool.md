<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./11-explicit-bool.html
[English]: ../en/cpp17/11-explicit-bool.html

# 显式布尔转换 - explicit operator bool

`explicit operator bool()` 是 C++11 引入的转换运算符形式, 它允许一个类型**只在布尔语境里**被当作条件使用, 而不会隐式转成 `int` 或参与算术运算

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/cast_operator) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/11-explicit-bool.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/11-explicit-bool/0.cpp) |  |

**为什么引入?**

- 「可判空」的智能指针、流对象、`optional` 都需要「能当条件用」
- 如果写成 `operator bool()`, 它会隐式转成 `int`, 于是 `ptr1 == ptr2` 会变成整数比较, `if (ptr + 1)` 也能编译 —— 全是 bug
- 需要一种「能用于 `if`, 但不能参与算术」的转换

**和普通 operator bool 的区别?**

- `operator bool()` —— 隐式转换, 可以变成任何接受 `bool`/`int` 的上下文, 危险
- `explicit operator bool()` —— 只在**布尔语境**生效, 其它场合必须显式 `static_cast<bool>`
- 布尔语境包括: `if` / `while` / `for` 的条件, `&&` `||` `!`, 三元运算符的条件, `static_assert`

## 一、基础用法和场景

### 定义

```cpp
class Token {
    bool valid_;
public:
    explicit Token(bool v) : valid_(v) {}

    explicit operator bool() const {
        return valid_;
    }
};
```

注意两个 `explicit`: 构造函数的 `explicit` 阻止 `Token t = true;` 这种隐式构造, 转换运算符的 `explicit` 阻止 `int x = t;`

### 布尔语境里可用

```cpp
Token good(true);
Token bad(false);

if (good) { }              // ok
while (bad) { }            // ok
bool r = good && !bad;     // ok: && / ! 是布尔语境
good ? 1 : 0;              // ok: 三元条件
```

### 非布尔语境必须显式转换

```cpp
int x = good;                    // 错误: 不允许隐式转 int
int y = static_cast<bool>(good); // ok(显式转换后是 0 或 1)

good + 1;                        // 错误: 不参与算术
```

这正是它相对 `operator bool()` 的价值: 阻止「意外地」把对象当数字用

### 标准库里的典型例子

```cpp
std::unique_ptr<int> p;

if (p) { }                     // ok
int n = static_cast<bool>(p);   // ok, n == 0

// int m = p;                   // 错误: 不能隐式转
```

`std::istream` 同理: `while (std::cin >> x)` 能工作, 靠的就是 `explicit operator bool`

### 与 `!` 运算符的关系

`!` 是布尔语境, 所以 `!obj` 是合法的。但注意 `!=` **不是**:

```cpp
if (!bad) { }         // ok

// if (good != bad) { }   // 需要 operator!=, explicit bool 不够
```

`!=` 会把两边都当操作数, 不做「转换成 bool」这一步 —— 所以想支持比较, 还得自己定义 `operator==`

## 二、真实案例 - STL 中的 explicit operator bool

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/ranges`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/ranges));`_CONSTEXPR17` 等为库内部宏, 阅读时可忽略

### ranges 的哨兵是可判定的

`ranges` 的边界哨兵需要在算法内部被当作「是否已到末尾」的布尔值使用。它用的正是 `explicit operator bool`:

```cpp
// MSVC STL · stl/inc/ranges (有删节)
constexpr explicit operator bool() const noexcept {
    return !_Mysize;
}
```

`noexcept` 是这里另一个细节 —— 转换运算符只做一次整数比较, 不可能抛异常, 标注 `noexcept` 让它在更多上下文中(比如 `noexcept(...)` 表达式里)可被安全使用

如果这里是普通的 `operator bool`, 那么「哨兵」就会隐式变成 `int`, 可以参与算术、可以和任意整型比较, 这在泛型算法里是灾难性的 —— 因为算法内部到处是模板, 杂散的隐式转换会悄悄选中错误的重载

> 小结: `explicit operator bool` 是「让类型可判定, 但不让类型变成数字」这个需求的标准答案. 标准库里所有「可判空/可判定」的类型都这样写

## 三、注意事项

### C++11 才有时, 语法是 explicit operator bool

`explicit operator bool` 在 C++11 就已经可用, 不是 C++17 新增. 本章放在这里, 是因为它与 C++17 的 `std::optional` / `std::variant` / `std::filesystem` 等大量「可判定」类型集中出现

C++11 之前的经典场景是 `safe bool` 惯用法(把转换运算符指向成员函数指针), 那个写法在 `explicit operator bool` 之后已经没有必要

### 不要写成 operator bool

```cpp
// 危险写法
operator bool() const { return valid_; }
```

一旦少了 `explicit`:

```cpp
Token a(true), b(false);
a + b;              // 编译通过! 结果 1
if (a == b)         // 走的是 bool == bool
int x = a;          // 编译通过, x == 1
```

这些通常都不是作者想要的

### 转换运算符不能有返回类型

```cpp
// explicit bool operator bool() const;    // 错误: 不能写返回类型
explicit operator bool() const;            // 正确
```

这是转换运算符的语法特点 —— 名字本身就是类型

### 与 operator== 的分工

`explicit operator bool` 不会自动带来比较能力。需要比较时必须显式定义:

```cpp
class Token {
public:
    explicit operator bool() const { return valid_; }
    bool operator==(const Token&) const = default;   // C++20
};
```

C++20 之前要手写 `operator==`

### const 修饰不能少

判空/判定通常不改变对象状态, 所以应该是 `const` 成员函数。少了 `const` 会导致 `const Token&` 无法在 `if` 里使用

### 不要在同一个类型上同时提供 && operator bool

某些古老代码会写 `operator bool() &&`(仅右值可转换)来限制用法。C++11 起这种写法已经被 `explicit operator bool` 取代, 不必再用

## 四、练习代码

### 练习代码主题

- 0 - [explicit operator bool — 布尔语境可用 / 禁止隐式转 int](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/11-explicit-bool/0.cpp)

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
d2x checker explicit-bool
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11(`explicit` 转换运算符)
> **后续优化**:
> - **C++17**:`std::optional` / `std::variant` / `std::filesystem::path` 等大量类型使用该模式, 使其成为事实标准
> - **C++20**:`operator==` 可 `= default`, 配合 explicit bool 让「可判定 + 可比较」类型的定义更简洁
>
> **教学提示**:语法本身属于 C++11; 本章列在 C++17 段是因为它是 C++17 标准库类型的基础设施之一

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
