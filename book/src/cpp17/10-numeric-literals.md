<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./10-numeric-literals.html
[English]: ../en/cpp17/10-numeric-literals.html

# 数字字面量 - binary literals and digit separators

C++14 引入了二进制字面量 `0b1010` 和数字分隔符 `1'000'000`. 两者都不改变任何语义 —— 它们只让**数字在源码里长得更像它想表达的东西**

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/integer_literal) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/10-numeric-literals.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/10-numeric-literals/0.cpp) |  |

**为什么引入?**

- 位操作代码里 `0x1F` 要心算成 `0001'1111`, 而想表达的其实是「低 5 位」
- 长数字 `1000000000` 数零容易数错, 少写一个零是经典 bug
- 十六进制、浮点数同样需要可读性支持

**和十六进制/八进制的区别?**

- `0x` —— 十六进制, 按 4 位一组对应二进制
- `0` 开头 —— 八进制, **极易与十进制混淆**(`010` 是 8 不是 10), 现代代码基本不用
- `0b` —— 二进制, 与位模式一一对应, 用于位标志最直观

## 一、基础用法和场景

### 二进制字面量

```cpp
int flags = 0b101;      // == 5

constexpr int READ    = 0b001;   // 1
constexpr int WRITE   = 0b010;   // 2
constexpr int EXECUTE = 0b100;   // 4
```

位标志用二进制写, 一眼就能看出哪一位是哪个权限 —— 用十进制或十六进制都需要脑内转换

### 组合与检查

```cpp
int perm = READ | EXECUTE;          // 0b101 == 5
bool can_write = (perm & WRITE) != 0;   // false
```

这比 `perm = 1 | 4;` 可读性高得多, 而且改位标志时不需要重新算数字

### 数字分隔符

```cpp
long long big = 1'000'000'000LL;     // 十亿
int hex = 0xFF'FF;                    // 65535
double pi = 3.141'592'653;
```

规则很宽松: `'` 可以出现在任意两位数字之间. 常见约定是按 3 位(十进制)或 4 位(十六进制/二进制)分组

### 二进制 + 分隔符组合

处理位掩码时按 4 位分组, 对应十六进制的一位:

```cpp
constexpr std::uint32_t mask = 0b1111'0000'1111'0000;
```

### 后缀与字面量的组合

```cpp
unsigned long long v = 1'000'000ULL;
float f = 1'000.5f;
```

分隔符与类型后缀互不干扰, 后缀仍然在最后

## 二、真实案例 - STL 中的数字字面量

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/xcharconv.h`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xcharconv.h) 与 [`stl/inc/xcharconv_ryu.h`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xcharconv_ryu.h))

### 用二进制写格式标志

`charconv` 的格式标志是一组互斥的枚举值, 用二进制直接表达「每一位代表一种格式」:

```cpp
// MSVC STL · stl/inc/xcharconv.h (有删节)
enum class chars_format {
    scientific = 0b001,
    fixed      = 0b010,
    hex        = 0b100,
    // ...
};
```

这三个值可以按位或组合(`chars_format::general` 就是 `scientific | fixed`). 用二进制写出, 「每个标志占一位」这个设计意图在源码里是可见的

### 数字分隔符用于大常量

在浮点转字符串的实现(Ryu 算法)里, 有一堆位数很长的常量, 分隔符让它们可核对:

```cpp
// MSVC STL · stl/inc/xcharconv_ryu.h (有删节)
// by long division. The largest possible float is: 340'282346638'528859811'704183484'516925440
```

```cpp
// MSVC STL · stl/inc/xcharconv_ryu.h (有删节)
} else if (_Precision < 1'000'000'000) {
```

第二个例子很典型: `1'000'000'000` 一眼看出是「十亿」, 而 `1000000000` 需要数零. 在需要人工核对数值的代码里, 分隔符的价值远不止美观

> 小结: 数字字面量的可读性改进看起来是「小事」, 但它影响的恰恰是最容易出错的地方 —— 手写常量. 标准库在最需要精确数字的算法实现里用了这些语法, 就是最好的说明

## 三、注意事项

### 别用八进制

```cpp
int a = 010;      // 这是 8, 不是 10!
int b = 0b1010;   // 想表达二进制就用 0b
```

以 `0` 开头的整数字面量是八进制。这是 C 语言遗留的历史包袱, 在现代代码里几乎只会造成误解

### 分隔符不能出现在首尾

```cpp
// int bad1 = '1000;      // 错误: 开头
// int bad2 = 1000';      // 错误: 结尾
// int bad3 = 10''00;     // 错误: 连续两个
int good  = 1'000;        // ok
```

### 分隔符不影响任何计算

```cpp
1'000 == 1000    // true, 完全等价
```

不要以为分隔符会创建「分段」的语义 —— 它纯粹是词法层面的可读性标记, 编译后没有任何痕迹

### 二进制字面量的类型

`0b101` 的类型推导规则与十进制一致: 能放进 `int` 就是 `int`, 否则取更宽的类型。需要特定位宽时, 显式加后缀或转换:

```cpp
auto x = 0b1111'1111'1111'1111'1111'1111'1111'1111;   // 类型可能是 unsigned int
std::uint32_t mask = 0b1111'1111;                     // 明确要 32 位
```

### C++14 之前不可用

二进制字面量和数字分隔符都是 **C++14** 引入的, 不是 C++17。本章放在 C++17 段是因为它们常与 C++17 的位操作、`std::byte` 等一起使用; 如果只看语法, 它们在 C++14 就已经可用

## 四、练习代码

### 练习代码主题

- 0 - [数字字面量 — 二进制位标志 / 数字分隔符](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/10-numeric-literals/0.cpp)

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
d2x checker numeric-literals
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++14(二进制字面量与数字分隔符)
> **后续优化**:
> - **C++17**:`std::byte` 让位操作有了专门的类型; 与二进制字面量配合更自然
> - **C++20**:`std::bit_cast`、`<bit>` 头文件, 位操作工具进一步完善
>
> **教学提示**:本章列在 C++17 段, 但语法本身是 C++14 的 —— 二者常一起使用, 便于集中讲解

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
