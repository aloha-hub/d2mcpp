<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./22-static-assert.html
[English]: ../en/cpp11/22-static-assert.html

# static_assert - 编译期断言

`static_assert` 是 C++11 引入的编译期断言: 条件不满足时**直接编译失败**, 并打印你给的消息. 它不产生任何运行时代码, 是把「这个假设必须成立」写进代码的方式

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/static_assert) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/22-static-assert.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/22-static-assert/0.cpp) |  |

**为什么引入?**

- 很多假设(比如「int 是 4 字节」「这个类型必须是 POD」)在运行期之前就已知, 却只能靠注释说明
- 违反假设时, 报错出现在离源头很远的地方(甚至变成运行期 UB), 极难定位
- 模板代码里尤其需要「前提检查」, 否则错误信息会指向内部实现而非调用点

**和 assert / 运行期检查的区别?**

| | `static_assert` | `assert` |
| --- | --- | --- |
| 检查时机 | 编译期 | 运行期 |
| 不满足时 | 编译失败 | 程序中止 |
| 运行开销 | 无 | 一次判断 |
| 可用条件 | 常量表达式 | 任意表达式 |

## 一、基础用法和场景

### 基本形态

```cpp
static_assert(sizeof(int) == 4, "本课程假设 int 是 4 字节");
```

第二个参数(C++11 起)是必填的字符串消息, 失败时会直接打印出来。**写好消息是这门技术的价值所在** —— 好的消息直接告诉读者「哪个假设破了」

### 检查尺寸与对齐

这是最常见的用途, 因为尺寸假设最容易在跨平台时悄悄失效:

```cpp
static_assert(sizeof(char) == 1, "char 必须恰好 1 字节");
static_assert(sizeof(void*) == 8, "本项目只支持 64 位平台");
static_assert(alignof(double) == 8, "double 需要 8 字节对齐");
```

### 检查类型关系

配合 `<type_traits>` 使用:

```cpp
static_assert(std::is_same_v<decltype(1), int>, "字面量 1 的类型是 int");
static_assert(std::is_integral_v<int>, "int 必须是整型");
static_assert(std::is_trivially_copyable_v<Header>, "Header 必须可 trivially copy");
```

### 在模板里做前提检查

这是 `static_assert` 最有价值的场景 —— 把错误从「编译器内部报错」变成「明确的契约违反」:

```cpp
template<typename T>
class Matrix {
    static_assert(std::is_arithmetic_v<T>, "Matrix 只支持数值类型");
    // ...
};

Matrix<int>    ok;
// Matrix<std::string>  // 编译失败, 并直接告诉你是类型不对
```

没有这个断言, 错误会出现在矩阵乘法等内部实现里, 报错几十行且与真实原因无关

### 可以写在哪些位置

```cpp
static_assert(sizeof(int) == 4, "a");   // 命名空间/全局作用域

class S {
    static_assert(sizeof(int) == 4, "b");   // 类内
};

void f() {
    static_assert(sizeof(int) == 4, "c");   // 函数内
}
```

三处都合法。条件必须是**常量表达式**

### 在 C++11 中的限制

C++11 要求 `static_assert` 的第二个参数(消息)。C++17 起消息可以省略:

```cpp
static_assert(sizeof(int) == 4);   // C++17 起 ok
static_assert(sizeof(int) == 4, "需要 4 字节");   // C++11 起
```

## 二、真实案例 - STL 中的 static_assert

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/vector));`_NODISCARD` / `_ENFORCE_MATCHING_ALLOCATORS` 为库内部宏, 阅读时可忽略

### 容器的类型契约

`vector` 在类定义处就用 `static_assert` 锁住了「元素类型必须是对象类型」:

```cpp
// MSVC STL · stl/inc/vector (有删节)
static_assert(!_ENFORCE_MATCHING_ALLOCATORS || is_same_v<_Ty, typename _Alloc::value_type>,
    "The C++ Standard forbids containers of non-object types "
    "because of [container.requirements]."
    );
```

这段的价值在于**消息本身就是文档**: 它告诉使用者「这是标准禁止的」, 而不是「模板在某个深处无法实例化」。当有人写 `vector<void>` 或 `vector<int&>` 时, 得到的就是这条明确信息, 而不是几十行内部报错

### ranges 里的约束检查

标准库也在用 `static_assert` 检查范围适配器的类型关系:

```cpp
// MSVC STL · stl/inc/vector (有删节)
static_assert(assignable_from<_Ty&, _RANGES range_reference_t<_Rng>>,
    "ranges::to requires the range to be assignable to the container's value type");
```

同样, 消息直接说明「哪条约束不满足」. 这是标准库在 concepts(C++20)之前能做到的最好的错误诊断方式

> 小结: `static_assert` 的价值不只是「检查」, 更是**把契约写在接口上**。标准库用它把「这个类型不能这样用」变成一条可读的消息, 而不是让使用者去猜编译器的内部报错

## 三、注意事项

### 条件必须是常量表达式

```cpp
int n = 4;
// static_assert(n == 4, "n 必须是 4");   // 错误: n 不是常量表达式

constexpr int k = 4;
static_assert(k == 4, "ok");              // ok
```

需要检查运行期才能确定的值, 用 `assert` 或显式 `if`

### 消息要具体, 不要写「assert failed」

```cpp
// 差: 失败时什么都不知道
static_assert(sizeof(int) == 4, "error");

// 好: 失败时直接知道哪个假设破了
static_assert(sizeof(int) == 4, "本课程假设 int 是 4 字节, 当前平台不满足");
```

在模板里尤其重要 —— 因为报错会出现在调用点之外, 消息是唯一的线索

### 不要用它替代 SFINAE

`static_assert` 失败是**硬错误**, 不会让候选退出重载决议:

```cpp
template<typename T>
void f(T x) {
    static_assert(std::is_integral_v<T>);
}

f(3.14);   // 硬错误: 编译失败
```

若想让「非整型」的调用静默地选择另一个重载, 应该用 `enable_if`(见 [SFINAE](./21-sfinae.md))或 C++20 的 `requires`

### 它不产生运行时代码

`static_assert` 在编译期完成检查后就被丢弃, 二进制里没有任何痕迹。所以不必担心「断言会不会拖慢程序」—— 它没有运行期成本

### 在模板中的实例化时机

`static_assert` 只有在模板被**实例化**时才检查。如果某个模板从未被实例化, 里面写错的断言不会报错:

```cpp
template<typename T>
void never_called() {
    static_assert(std::is_integral_v<T>);   // 只要不实例化就不检查
}
```

这是好事(允许「条件成立的实例化」)也是坑(可能漏测)。想强制检查, 可以用 `static_assert` 配合显式实例化

## 四、练习代码

### 练习代码主题

- 0 - [static_assert — 尺寸检查 / 类型关系 / 模板契约](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/22-static-assert/0.cpp)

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
d2x checker static-assert
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11
> **后续优化**:
> - **C++17**:消息参数可省略; 支持更多常量表达式上下文
> - **C++20**:`requires` 表达式可以承担一部分「前提检查」的职责, 且是软失败(参与重载决议)
> - **C++26**:`static_assert` 的条件支持更多语境(如结构化类型的常量求值)
>
> **教学提示**:本课练习以 c++23 编译, 但只使用 C++11 可用的形式(消息必填的写法在 c++23 下同样合法)

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
