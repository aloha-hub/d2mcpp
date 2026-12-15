<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./06-relaxed-constexpr.html
[English]: ../en/cpp14/06-relaxed-constexpr.html

# 放宽的 constexpr - relaxed constexpr

C++14 大幅放宽了 `constexpr` 函数的限制. C++11 里它基本只能是「单条 return + 三目 + 递归」, C++14 起可以正常写局部变量、循环、`if`/`switch`、多条语句 —— 编译期计算终于变得像写普通函数一样自然

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/constexpr) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/06-relaxed-constexpr.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/06-relaxed-constexpr/0.cpp) |  |

**为什么引入?**

- C++11 的 `constexpr` 函数限制太严, 稍微复杂一点的计算就只能写成递归, 可读性极差
- 「编译期算出来的值」本来就是普通计算, 没有理由强制函数式风格
- 模板元编程写起来痛苦, 很多场景其实只想「在编译期跑一段普通代码」

**C++11 与 C++14 的差别?**

| 能力 | C++11 | C++14 |
| --- | --- | --- |
| 局部变量 | 禁止 | 允许(但必须是字面值类型且初始化) |
| 循环 `for`/`while` | 禁止 | 允许 |
| `if` / `switch` | 只能用三目 | 允许 |
| 修改局部变量 | 禁止 | 允许 |
| 返回类型 | 必须是字面值类型 | 放宽 |
| 函数体 | 单条 `return` | 任意多条语句 |

## 一、基础用法和场景

### C++11 的写法: 递归 + 三目

```cpp
constexpr int factorial_cxx11(int n) {
    return n <= 1 ? 1 : n * factorial_cxx11(n - 1);
}
```

能算出正确结果, 但读者需要自己把递归「展开成循环」才能理解

### C++14: 直接写循环

```cpp
constexpr int factorial_cxx14(int n) {
    auto result = 1;                      // 局部变量
    for (int i = 2; i <= n; ++i) {        // 循环
        result *= i;                      // 修改局部变量
    }
    return result;
}
```

两者结果完全一致, 但后者对读者友好得多。这是本课最核心的对比

### if / switch 也能用

```cpp
constexpr int abs_value(int x) {
    if (x < 0) {
        return -x;
    }
    return x;
}
```

C++11 里只能写成 `return x < 0 ? -x : x;`

### 依然能在编译期求值

放宽限制**不改变**「如何在编译期使用」的规则 —— 放进 `static_assert` 或 `constexpr` 变量初始化处, 就强制编译期:

```cpp
static_assert(factorial_cxx14(5) == 120, "编译期算出 5! == 120");
```

一旦出现在这些上下文, 编译器**必须**把整个计算在编译期完成, 算不出来就报错

### constexpr lambda(C++14 顺序说明)

C++14 起 lambda 也可以写在 `constexpr` 函数里, 但 **lambda 的 `operator()` 隐含 constexpr 是 C++17 才有的**。C++14 中可以显式标注:

```cpp
auto f = [](int n) constexpr {
    int s = 0;
    for (int i = 1; i <= n; ++i) { s += i; }
    return s;
};
```

C++17 之后这个 `constexpr` 可以省略, 见 [constexpr lambda](../cpp17/09-constexpr-lambda.md)

### 编译期 vs 运行期: 同一个函数

`constexpr` 是**能力**, 不是**强制**。同一份代码在两处调用, 一处编译期求值, 一处运行期执行:

```cpp
constexpr int a = factorial_cxx14(5);   // 编译期

int n = read_from_input();
int b = factorial_cxx14(n);              // 运行期 —— 完全正常
```

## 二、真实案例 - STL 中放宽后的 constexpr

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/charconv`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/charconv))

### 编译期数字转换表

`charconv` 需要一张十六进制数字表, 用 constexpr 数组在编译期生成:

```cpp
// MSVC STL · stl/inc/charconv (有删节)
inline constexpr char _Charconv_digits[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e',
    'f', 'A', 'B', 'C', 'D', 'E', 'F'};
```

这只是一张写好的表。真正的价值体现在下面的分支逻辑里 —— `charconv` 内部大量使用 `if constexpr` 和 constexpr 函数做格式分派:

```cpp
// MSVC STL · stl/inc/charconv (有删节)
if constexpr (is_signed_v<_RawTy>) {
```

那行 `if constexpr` 是 C++17 的能力, 但它所在的整个 `charconv` 实现风格 —— **把大量逻辑放在编译期决定, 运行期只执行确定下来的那一条路径** —— 正是 C++14 放宽 `constexpr` 之后才变得可行的写法

在 C++11 时代, 这类「编译期分派 + 表生成」只能靠模板特化和宏拼出来, 代码量是现在的数倍

> 小结: 放宽 `constexpr` 的意义不只是「少写递归」。它让**编译期计算回归普通代码的写法**, 从而能承载真实规模的逻辑 —— 标准库的 `charconv`、`format`、`ranges` 都建立在这个基础上

## 三、注意事项

### 局部变量必须是字面值类型

```cpp
constexpr int f() {
    std::string s = "x";   // 错误: std::string 不是字面值类型
    return 0;
}
```

C++14 允许局部变量, 但类型必须是**字面值类型**(能在编译期完全表示)。C++20 起允许在 constexpr 中使用 `new`/`delete`(只要在同一个求值内释放), 范围又扩大了一些

### 编译期求值必须有界

```cpp
constexpr int loop_forever() {
    int i = 0;
    while (true) { ++i; }    // 编译期求值时会触发编译器上限并报错
}
```

编译器对 constexpr 求值的步骤数有实现定义的上限。死循环在编译期会变成「超出步骤上限」的错误, 而不是挂住

### 错误信息可能很难读

一旦 constexpr 函数在编译期求值失败, 报错通常包含整条求值链。定位技巧: 先把函数改成运行期版确认逻辑正确, 再加回 `constexpr`

### 不要滥用: 编译期不是免费的

把大量计算搬到编译期会显著增加编译时间。经验法则:

- 结果需要在**编译期**使用(数组维度、模板实参、`static_assert`)→ 用 constexpr
- 只是「顺手能写成 constexpr」→ 不必强求

### C++11 的 constexpr 仍然有效

放宽不等于废除。C++14 完全兼容 C++11 的写法, 现有的单返回式 constexpr 函数不需要改。新代码用循环写法更清晰

## 四、练习代码

### 练习代码主题

- 0 - [放宽的 constexpr — 局部变量 / 循环 / 多语句 / constexpr lambda](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/06-relaxed-constexpr/0.cpp)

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
d2x checker relaxed-constexpr
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11(constexpr); C++14 放宽函数体限制
> **后续优化**:
> - **C++14**:局部变量、循环、多语句(本章内容)
> - **C++17**:`constexpr` lambda 的 `operator()` 隐含 constexpr, 见 [constexpr lambda](../cpp17/09-constexpr-lambda.md)
> - **C++20**:constexpr 中允许 `new`/`delete`、虚函数调用、`try`-`catch`; 引入 `consteval`(必须编译期)与 `constinit`
> - **C++23**:constexpr 支持更多标准库类型(`std::unique_ptr` 等)
>
> **教学提示**:本课前置章节是 [constexpr](./../cpp11/07-constexpr.md)(C++11 的限制部分)

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
