<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./02-inline-variables.html
[English]: ../en/cpp17/02-inline-variables.html

# 内联变量 - inline variables

C++17 允许在变量声明上加 `inline`, 让同一个变量可以在多个翻译单元里被定义而只保留一份. 这条规则原本只属于函数, 现在扩展到了变量 —— 直接结果是: **头文件里的全局变量和类内静态成员不再需要在 .cpp 里二次定义**

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/inline) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/02-inline-variables.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/02-inline-variables/0.cpp) |  |

**为什么引入?**

- 头文件里写 `int g = 1;` 会被每个包含它的 TU 各定义一次, 链接时重复定义错误
- 类内静态成员 `static int count;` 必须在一个 .cpp 里补一次定义, 否则链接失败 —— 而一旦头文件里的类被模板化, 这件事就变成灾难
- 模板的静态成员、`constexpr` 静态成员都需要「每个 TU 都有定义但不冲突」, 这正是 `inline` 能提供的语义

**和 C++14 的写法有什么区别?**

- C++14: 头文件里声明、某个 `.cpp` 里定义 —— 漏掉就链接错误
- C++17: `inline` 变量直接在头文件里定义, 所有 TU 共享同一个实体
- `constexpr` 静态数据成员在 C++17 起**隐含 inline**, 所以连 `inline` 都不用写

## 一、基础用法和场景

### 头文件里的全局变量

```cpp
// config.h  (C++17)
inline int global_counter = 0;
```

每个包含 `config.h` 的 TU 都能看到 `global_counter`, 链接后只有一份. C++14 里只能写成 `extern int global_counter;` 加一个 `.cpp` 定义

### 类内静态成员就地定义

```cpp
struct Config {
    static inline const char* name = "d2mcpp";
    static constexpr int version = 3;
};
```

- `name` 用 `inline` 就地定义, 不需要类外那一行 `const char* Config::name = ...`
- `version` 是 `constexpr` 静态成员, C++17 起**隐含 inline**, 也不需要类外定义

在 C++14 里, 只要程序里有人**取地址**或按引用使用 `Config::version`, 就必须补 `const int Config::version;`

### 内联变量在程序中只有一个实体

```cpp
const auto* p1 = &Config::version;
const auto* p2 = &Config::version;
// p1 == p2 恒成立
```

这是 `inline` 变量与「每个 TU 各自一份 `static` 变量」的根本区别: 前者的地址在所有 TU 中一致, 后者每个 TU 各有一份拷贝

### 与 constexpr 的关系

```cpp
// C++14: 需要类外定义才能 ODR-use
struct A { static constexpr int n = 5; };
constexpr int A::n;        // 必须补这一行

// C++17: 什么都不用写
struct B { static constexpr int n = 5; };
```

`inline constexpr` 的组合在头文件里写常量时非常常用:

```cpp
inline constexpr double kPi = 3.141592653589793;
```

## 二、真实案例 - STL 中的内联变量

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/type_traits`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits));`_EXPORT_STD` 为库内部宏, 阅读时可忽略

### 变量模板的显式特化需要 inline

标准库的类型萃取后来都做成了变量模板 `xxx_v`. 当某个特化需要给出**显式定义**时, 就必须用 `inline`, 否则在多个 TU 中包含头文件会产生重复定义:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
template <>
inline constexpr bool _Is_trivially_swappable_v<byte> = true;
```

这里的 `template <>` 表示「对 `byte` 这个具体类型的全特化」, `inline` 保证它在整个程序里只有一份定义. 标准库里所有 `_v` 系列的显式特化都是这个形态 —— 这是 `inline` 变量被引入后, 头文件-only 库得以成立的直接原因之一

> 小结: `inline` 变量把「头文件里可以有定义」这条原本只属于函数和类的特权, 扩展到了普通变量. 它是 header-only 库、模板静态成员、以及 `constexpr` 常量能在头文件里安全定义的基础

## 三、注意事项

### inline 不是「让编译器内联展开」

这是最常见的误解. 对变量而言, `inline` **与代码内联优化毫无关系**, 它只表示「允许多个 TU 各有一份定义, 链接器合并成一份」. 变量不存在「展开」这回事

### 静态局部变量不是 inline 变量

```cpp
inline int& counter() {
    static int n = 0;      // 这个是函数内静态变量, 每个 TU... 实际上也只有一份
    return n;
}
```

函数内的 `static` 局部变量本来就只有一份(即使函数是 inline), 这是另一条规则. 不要把两者混为一谈

### 不要给「本来就该每 TU 一份」的东西加 inline

如果某个变量的语义确实是「每个 TU 独立一份」(比如用于调试计数的 `static int per_tu_count;`), 加 `inline` 会改变语义, 把它变成全局共享. 加之前先想清楚需要哪种

### C++17 之前不能这么写

`inline` 变量是 C++17 才有的. 在 C++14 里写 `inline int x = 0;` 是语法错误. 需要兼容旧标准时, 退回 `extern` + 单一 `.cpp` 定义的写法

### 与 constexpr 的取舍

`inline constexpr` 与 `constexpr` 的区别在于**是否要能取地址 / ODR-use**:

- 只当值用 → `constexpr` 就够
- 需要取地址、按引用传递 → 用 `inline constexpr`, 或确保 C++17 以上(此时 `constexpr` 静态成员已隐含 inline)

## 四、练习代码

### 练习代码主题

- 0 - [内联变量 — 类内静态成员就地定义 / 地址唯一](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/02-inline-variables/0.cpp)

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
d2x checker inline-variables
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++17
> **后续优化**:
> - **C++17 同时**:`constexpr` 静态数据成员隐含 `inline`, 免去类外定义
> - **C++20**:`inline` 可用于 `constinit` 变量, 保证静态初始化顺序
>
> **教学提示**:本课练习以 c++23 编译; `inline` 语义自 C++17 起未变

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
