<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./09-constexpr-lambda.html
[English]: ../en/cpp17/09-constexpr-lambda.html

# constexpr lambda - 常量表达式中的 lambda

C++17 起, lambda 的 `operator()` 默认就是 `constexpr` 的 —— 只要函数体里的操作允许在常量表达式中求值, 这个 lambda 就能在编译期被调用. 这让 lambda 从「运行期的语法糖」变成了「与普通函数平级的编译期工具」

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/lambda) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/09-constexpr-lambda.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/09-constexpr-lambda/0.cpp) |  |

**为什么引入?**

- C++14 的 lambda 不能出现在常量表达式里, 于是 `static_assert`、数组长度、模板实参这些位置只能用普通函数
- 需要「临时定义一个函数, 用完就扔」的编译期计算, 用 lambda 最自然, 但之前做不到
- 标准库的类型萃取、`ranges` 内部有大量「只需用一次的小函数」, 用 lambda 表达更清晰

**和普通 constexpr 函数的区别?**

- 语义上等价: `constexpr auto f = [](int x) { return x * 2; };` 与 `constexpr int f(int x) { return x * 2; }` 能力相同
- 但 lambda 是**表达式**, 可以内联在使用处, 不需要在命名空间层级开一个名字
- 捕获能力也保留: `[n](int x)` 可以携带编译期状态

## 一、基础用法和场景

### 在 static_assert 中使用

```cpp
constexpr auto square = [](int x) { return x * x; };

static_assert(square(5) == 25);    // 编译期求值
```

注意 `square` 本身必须声明为 `constexpr` —— lambda 的 `operator()` 是 constexpr 的, 但**lambda 对象**要能在常量表达式中使用, 变量也得是 `constexpr`

### 用作数组长度

```cpp
constexpr int n = square(3);
int arr[n] {};      // n 是编译期常量
```

### 泛型 constexpr lambda

```cpp
constexpr auto twice = [](auto x) { return x + x; };

static_assert(twice(21) == 42);
```

泛型 lambda 的 `operator()` 是模板, 每个实例化出来的版本同样隐含 constexpr

### 带捕获的 constexpr lambda

捕获的变量本身是常量时, 带捕获的 lambda 依然可以是 constexpr:

```cpp
constexpr int base = 10;
constexpr auto add_base = [base](int x) { return x + base; };

static_assert(add_base(5) == 15);
```

如果捕获的是非 constexpr 变量, lambda 仍然可用, 只是不能在编译期求值

### 在 STL 算法里

```cpp
std::array<int, 5> a { 5, 3, 1, 4, 2 };

constexpr auto is_even = [](int x) { return x % 2 == 0; };
auto it = std::find_if(a.begin(), a.end(), is_even);
```

这里的 `constexpr` 并不加速运行期查找 —— 它的价值在于「同一个 lambda 也能用于编译期场景」, 而不用为两种场景各写一份

## 二、真实案例 - STL 中的 constexpr lambda

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/chrono`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/chrono));`_STL_INTERNAL_STATIC_ASSERT` 等为库内部宏, 阅读时可忽略

### 用立即调用的 constexpr lambda 计算静态成员

`chrono` 的 `hh_mm_ss` 需要计算「这个 duration 的小数部分有几位」, 结果必须是编译期常量(因为它是 `static constexpr` 成员), 计算过程却需要循环和多个局部变量 —— 这正是 constexpr lambda 的典型场景:

```cpp
// MSVC STL · stl/inc/chrono (有删节)
static constexpr unsigned int fractional_width = [] {
    // Returns the number of fractional digits of _Num / _Den in the, range [0, 18].
    // If it can't be represented, 6 is returned.
    // Example: _Fractional_width(1, 8) would return 3 for 0.125.

    _STL_INTERNAL_STATIC_ASSERT(_Duration::period::num > 0); // N5001 [time.duration.general]/3
    _STL_INTERNAL_STATIC_ASSERT(_Duration::period::den > 0); // N5001 [ratio.ratio]/1, /2.2

    auto _Den                       = _Duration::period::den;
    unsigned int _Power_of_2_in_den = 0u;
    unsigned int _Power_of_5_in_den = 0u;
    for (; _Den % 2 == 0; _Den /= 2, ++_Power_of_2_in_den) {
    }
    // ...
}();
```

注意结尾的 `()` —— 这是一个**立即调用**的 lambda(IIFE). 整个表达式在编译期执行完毕, 结果赋给 `static constexpr` 成员

在 C++17 之前, 同样的逻辑必须写成一个独立的 `constexpr` 辅助函数, 或者塞进一个 `struct` 的静态成员里. 现在它可以「就地」完成, 而且中间变量不会污染任何命名空间 —— 这是标准库大量使用这一模式的原因

> 小结: constexpr lambda 让「一次性编译期计算」可以写在它被使用的位置. 配合立即调用写法, 它成了实现复杂 `constexpr` 初始化的标准手法

## 三、注意事项

### lambda 对象本身要 constexpr

`operator()` 是 constexpr, 不等于「变量是 constexpr」:

```cpp
auto f = [](int x) { return x * 2; };

// static_assert(f(1) == 2);    // 错误: f 不是常量表达式
constexpr auto g = [](int x) { return x * 2; };
static_assert(g(1) == 2);       // ok
```

这是最容易卡住的一点 —— 报错信息通常指向「不是常量表达式」, 而不是「lambda 不支持」

### 函数体必须允许 constexpr

lambda 隐含 constexpr 只是「允许」, 不是「保证」. 如果函数体里有 `new`、`reinterpret_cast`、I/O 等不允许的操作, 它在运行期依然可用, 只是不能在编译期求值

### 捕获引用时可 constexpr 性受限

```cpp
int n = 5;
auto f = [&n] { return n; };     // n 不是常量 → f 不能在编译期求值
```

按引用捕获非 constexpr 变量时, 即使 lambda 变量本身是 `constexpr`, 也无法在编译期求值

### mutable lambda 基本用不了 constexpr

带 `mutable` 的 lambda 在 C++17 中不能在常量表达式中调用(因为会修改状态). C++23 放宽了部分情形, 但不要依赖这一点

### 立即调用: 注意可读性

```cpp
constexpr auto value = [] {
    // 十几行计算
    return result;
}();
```

这种 IIFE 风格在标准库里很好用, 但在业务代码里会让读者停顿 —— 「为什么这里有个函数立刻就被调用了?」. 适度使用, 通常不超过十几行

## 四、练习代码

### 练习代码主题

- 0 - [constexpr lambda — static_assert / 数组长度 / 带捕获](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/09-constexpr-lambda/0.cpp)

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
d2x checker constexpr-lambda
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++17(lambda 的 `operator()` 隐含 constexpr)
> **后续优化**:
> - **C++17 同时**:`constexpr` lambda 可用于 `constexpr` 变量的初始化
> - **C++20**:`constexpr` 函数中允许更多操作(动态分配、虚函数调用等), 从而扩大 constexpr lambda 的适用范围
> - **C++23**:`static operator()`, 让无捕获 lambda 不占用 `this`
>
> **教学提示**:本课练习以 c++23 编译, 但核心能力在 C++17 就已完整

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
