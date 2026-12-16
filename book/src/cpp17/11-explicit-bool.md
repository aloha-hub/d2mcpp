<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./11-explicit-bool.html
[English]: ../en/cpp17/11-explicit-bool.html

# 显式布尔转换 - explicit operator bool

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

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
- `explicit operator bool()` —— 只在**布尔语境**生效, 也支持显式转换及 bool 的直接初始化，例如 bool b(obj) 或 bool b{obj}；不允许一般的隐式数值转换
- 布尔语境包括: `if` / `while` / `for` 的条件, `&&` `||` `!`, 三元运算符的条件, `static_assert`

## 一、基础用法和场景

### 定义

<!-- cpp-check: std=c++11 headers=type_traits -->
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
<!-- cpp-check-after:
static_assert(!std::is_convertible<Token, bool>::value, "no implicit conversion");
static_assert(std::is_constructible<bool, Token>::value, "direct bool initialization");
static_assert(!std::is_convertible<Token, int>::value, "no accidental arithmetic conversion");
-->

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

## 二、真实案例 - STL 内部的对象存在状态

仓库内置 [ranges 的 _Defaultabox](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/ranges#L332-L334) 使用下面的转换报告内部对象是否存在：

```cpp
constexpr explicit operator bool() const noexcept {
    return _Engaged;
}
```

它是 ranges 内部存储包装器的状态检查，不是“所有边界哨兵都可转换到 bool”的规则。explicit 限制转换使用语境，const 允许在只读对象上查询；具体类型是否提供这种接口应以其声明为准。

## 三、注意事项

### C++11 才有时, 语法是 explicit operator bool

`explicit operator bool` 在 C++11 就已经可用, 不是 C++17 新增. 本章放在这里, 是因为这里与 C++17 的 std::optional 等具体可判定类型一起展示；std::variant 和 std::filesystem 不能整体概括为有 operator bool 的类型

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

### explicit 可以与引用限定符组合

<!-- cpp-check: std=c++11 headers=type_traits -->
```cpp
struct TokenOnce {
    explicit operator bool() && { return true; }
};
```
<!-- cpp-check-after:
static_assert(std::is_constructible<bool, TokenOnce&&>::value, "rvalue-qualified conversion");
static_assert(!std::is_constructible<bool, TokenOnce&>::value, "lvalue rejected");
-->

这里的 && 限制对右值对象调用，explicit 限制隐式转换语境，两者解决不同问题，不互相替代。是否需要这种限定由类型的接口语义决定。

## 四、练习代码

### 练习代码主题

- 0 - [explicit operator bool — 布尔语境可用 / 禁止隐式转 int](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/11-explicit-bool/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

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
