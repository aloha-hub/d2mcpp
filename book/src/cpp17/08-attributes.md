<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./08-attributes.html
[English]: ../en/cpp17/08-attributes.html

# 标准属性 - attributes

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

C++11 引入了统一的属性语法 `[[attr]]`, C++17 又补充了三个几乎每天都会用到的: `[[nodiscard]]`、`[[maybe_unused]]`、`[[fallthrough]]`. 这三个属性主要表达诊断意图，不改变原本的返回值或 switch 执行路径；其他属性可能有不同语义，例如 noreturn 的契约和 no_unique_address 的布局影响, 但能让编译器在「这里很可能有 bug」时发出警告

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/attributes) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/08-attributes.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/08-attributes/0.cpp) |  |

**为什么引入?**

- 编译器扩展属性五花八门(`__attribute__`、`__declspec`), 不可移植
- 「返回值不该被忽略」「这个变量是有意不用的」「这个贯穿是有意的」这三类意图极其常见, 却无法用语言表达
- 需要一个跨编译器统一、且能与未来新属性共存的语法

**属性和编译器警告的区别?**

- 警告 —— 编译器**自己猜**你有没有写错, 猜错就会有噪音
- 属性 —— **你明确告诉**编译器意图, 编译器据此判断是否异常
- 这正好消除了「要么噪音太多、要么干脆关掉警告」的两难

## 一、基础用法和场景

### [[nodiscard]]: 返回值不该被忽略

用在函数、类型或枚举上, 表示「丢弃返回值几乎肯定是 bug」:

```cpp
[[nodiscard]] int compute(int x) {
    return x * 2;
}

compute(21);        // 警告: 返回值被丢弃
int r = compute(21); // ok
```

标准库里最常见的例子是 `std::vector::empty()`、各种 `size()`、以及返回错误码的函数 —— 忽略它们的返回值通常意味着逻辑错误

C++20 起还能带原因:

```cpp
// C++20
[[nodiscard("check the error code")]] int open_file(const char* path);
```

### [[maybe_unused]]: 有意不使用

用于变量、参数、函数、类型, 表示「不用它是故意的, 别警告我」:

```cpp
[[maybe_unused]] int debug_only = 42;

void callback(int id, [[maybe_unused]] int flags) {
    use(id);      // flags 暂时不用, 但保留参数是接口需要
}
```

这比「强转 `(void)x`」更清晰: `(void)` 只是把警告压掉, `[[maybe_unused]]` 表达的是意图

### [[fallthrough]]: switch 贯穿是故意的

`switch` 里少写 `break` 是最经典的一类 bug, 但有时候贯穿确实是想要的. 属性让意图显式化:

```cpp
switch (code) {
    case 1:
        handle_one();
        [[fallthrough]];      // 明确表示: 继续执行 case 2
    case 2:
        handle_two();
        break;
    default:
        break;
}
```

没有这个属性时, 编译器会警告「隐式贯穿」; 有了它, 警告消失而语义不变

### 属性的位置

属性可以放在声明的大部分位置, 但位置决定了它修饰什么:

```cpp
[[nodiscard]] int f();          // 修饰函数
int g([[maybe_unused]] int x);  // 修饰参数
[[maybe_unused]] int v = 0;     // 修饰变量
```

写错位置时, 编译器通常会忽略该属性并给出警告(某些情况下是错误)

### 其他常用标准属性

| 属性 | 标准 | 用途 |
| --- | --- | --- |
| `[[noreturn]]` | C++11 | 函数不会正常返回(如 `abort`) |
| `[[deprecated]]` | C++14 | 标记已废弃, 使用时警告 |
| `[[nodiscard]]` | C++17 | 返回值不该忽略 |
| `[[maybe_unused]]` | C++17 | 有意不使用 |
| `[[fallthrough]]` | C++17 | switch 有意贯穿 |
| `[[likely]]` / `[[unlikely]]` | C++20 | 分支预测提示 |

## 二、真实案例 - STL 中的属性

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/chrono`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/chrono) 与 [`stl/inc/yvals_core.h`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/yvals_core.h))

### [[fallthrough]] 在时间解析里的实际使用

`chrono` 解析时区名时, 有一段多分支的 switch, 其中某些分支确实需要贯穿:

```cpp
// MSVC STL · stl/inc/chrono (有删节)
[[fallthrough]];
```

标准库自己在用这个属性, 因为一旦漏掉 `break`, 解析逻辑就会错, 而「故意贯穿」和「忘了写 break」在文本上看起来一模一样 —— 属性让两者可区分

### [[nodiscard]] 的库内部宏

MSVC STL 内部把 `[[nodiscard]]` 包成了宏 `_NODISCARD`, 以便在不同编译器下统一处理:

```cpp
// MSVC STL · stl/inc/yvals_core.h (有删节)
// vcruntime.h defines _NODISCARD to [[nodiscard]]
```

所以你在阅读标准库源码时会看到 `_NODISCARD` 而不是 `[[nodiscard]]` —— 它们是同一件事, 只是通过宏做了兼容层

> 小结: 属性的本质是「把意图写成代码」. 它的价值不在于改变程序行为, 而在于让工具能在你违反意图时精确地提醒你 —— 而不会误报

## 三、注意事项

### 属性不是保证, 编译器可以忽略

标准允许编译器忽略任何它不认识的属性（是否给出警告取决于实现）。所以不能靠属性实现控制流 —— 比如不要以为 `[[noreturn]]` 就真的不会有返回值, 违反它只是未定义行为

### [[nodiscard]] 会传染

如果某个类型被标记为 `[[nodiscard]]`, 丢弃按值返回该类型的函数调用结果时也鼓励产生诊断；仅返回该类型的引用不自动受这条类型属性规则约束，函数自身可另外标 nodiscard:

<!-- cpp-check: std=c++17 headers=type_traits -->
```cpp
struct [[nodiscard]] Error { int code; };

Error may_fail();     // 这里的返回值也不能忽略
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(may_fail()), Error>::value, "result type");
-->

标记在某类型上时要考虑这个连锁效应, 通常只对「纯错误/状态类型」这样做

### 位置放错会被忽略

<!-- cpp-check: std=c++17 expect=fail diagnostic="attribute" -->
```cpp
int [[nodiscard]] f();     // 属性位置无效；可能直接报错，不能依赖它只警告后忽略
[[nodiscard]] int f();     // 正确
```

这类错误很隐蔽: 代码能编译, 但属性完全没生效. 编译器的 `-Wattributes` 类警告要开着

### 不要把 [[maybe_unused]] 当万能消音器

如果真的是写错了(比如漏用了本该用的参数), `[[maybe_unused]]` 会把警告压掉, 让 bug 更难发现。只在「接口需要保留参数」这类确定性的场景使用

### C++17 之前只有部分可用

`[[noreturn]]`(C++11)、`[[deprecated]]`(C++14) 在 C++17 之前就有, 但 `nodiscard` / `maybe_unused` / `fallthrough` 是 C++17 新增。需要兼容旧标准时, 这些属性编译器通常仍支持(作为扩展), 但严格来说不合法

## 四、练习代码

### 练习代码主题

- 0 - [标准属性 — nodiscard / maybe_unused / fallthrough](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/08-attributes/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker attributes
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:属性语法 `[[...]]` 为 C++11; `nodiscard` / `maybe_unused` / `fallthrough` 为 C++17
> **后续优化**:
> - **C++20**:`[[nodiscard("reason")]]` 可带原因; 新增 `[[likely]]` / `[[unlikely]]` / `[[no_unique_address]]`
> - **C++23**:`[[assume]]`(编译器假设)
>
> **教学提示**:本课聚焦 C++17 新增的三个高频属性

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
