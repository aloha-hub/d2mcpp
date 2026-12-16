<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./06-auto-nttp.html
[English]: ../en/cpp17/06-auto-nttp.html

# auto 非类型模板参数 - auto non-type template parameter

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

C++17 允许把非类型模板参数写成 `template<auto N>`, 让参数的类型也由实参推导. 在 C++14 里非类型参数必须写死类型(`template<int N>`), 想同时支持 `int` 和 `char` 只能写两份模板

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/template_parameters) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/06-auto-nttp.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/06-auto-nttp/0.cpp) |  |

**为什么引入?**

- 非类型模板参数的类型必须显式写出, 于是「接任意整型常量」的模板要写 `template<int>`, `template<long>`, `template<char>` 三份
- 编译期常量有很多种类: 整型、枚举、指针、引用、成员指针 —— 每种都写一遍模板不现实
- 与 CTAD、泛型 lambda 一起构成了 C++17 「让编译器多推导、让作者少重复」的整体方向

**和 template&lt;int N&gt; 的区别?**

- `template<int N>` —— 实参必须是能转成 `int` 的值, `'a'` 会被转成 97, 类型信息丢失
- `template<auto N>` —— 实参的**静态类型被完整保留**, `Fixed<'a'>` 里 `N` 的类型就是 `char`
- 后者对枚举尤其重要: 不需要知道底层类型就能接住枚举值

## 一、基础用法和场景

### 基本形态

<!-- cpp-check: std=c++17 reject=c++14 headers=type_traits -->
```cpp
template<auto N>
struct Fixed {
    static constexpr auto value = N;
};

static_assert(Fixed<42>::value == 42);      // 42, 类型 const int
static_assert(Fixed<'a'>::value == 'a');     // 'a', 类型 const char(不是 int!)
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(Fixed<'a'>::value), const char>::value, "auto NTTP preserves char");
-->

注意 `value` 的类型是 `const char` 而不是 `const int` —— 这正是 `auto` 保留了实参静态类型的结果

### 枚举值

```cpp
enum class Color { red = 1, green = 2 };

template<auto N>
struct Tag {};

Tag<Color::green> t;   // 不需要知道 Color 的底层类型
```

在 C++14 里要给枚举写非类型模板参数, 得先 `static_cast` 到具体整型, 类型信息就丢了

### 指针与引用

C++17 的 `auto` NTTP 也支持指针和引用(要求指向具有静态存储期的对象):

```cpp
int global = 42;

template<auto& Ref>
struct Reader {
    static int get() { return Ref; }
};

Reader<global>::get();   // 42
```

这是「把变量本身当模板参数」的写法, 在需要编译期绑定的场景(如日志分类、配置项)里很有用

### 配合 if constexpr 做类型分派

`auto` NTTP 与 `if constexpr` 组合, 可以在编译期按**值**分派:

```cpp
template<auto N>
constexpr const char* describe() {
    if constexpr (std::is_same_v<decltype(N), char>) {
        return "a character";
    } else if constexpr (std::is_integral_v<decltype(N)>) {
        return "an integer";
    } else {
        return "something else";
    }
}

describe<'x'>();   // "a character"
describe<42>();    // "an integer"
```

## 二、真实案例 - STL 中的 auto 非类型模板参数

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/ranges`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/ranges));`_STD_BEGIN` 等为库内部宏, 阅读时可忽略

### 用无效模板参数做编译期检查

标准库有一个巧妙的技巧: 声明一个只声明不定义的模板, 参数是 `auto`, 然后把它放进 `requires` 或类型检查位置。如果表达式不是常量, 模板参数替换就会失败, 从而让整个检查以 SFINAE 方式失败:

```cpp
// MSVC STL · stl/inc/ranges (有删节)
template <auto> // _Require_constant<E> is a valid template-id iff E is a constant expression of structural type
struct _Require_constant;
```

注释已经说得很清楚: `_Require_constant<E>` 只有在 `E` 是「结构化类型的常量表达式」时才是一个合法的模板 id. 这里用的不是 `<int>` 或 `<bool>`, 而是 `<auto>` —— 因为要检查的常量可以是任意类型

这个手法在 C++17 之前做不到: 写死类型的非类型参数必须接受隐式转换, 无法保留「这个概念到底是什么类型」的信息

> 小结: `template<auto>` 的意义不只是「少写一个类型名」, 它让模板能接住「任意编译期常量」这一类而无需枚举所有可能性。标准库用它来实现通用的常量性检查

## 三、注意事项

### 浮点数直到 C++20 才支持

```cpp
template<auto N> struct T {};

T<3.14> t;    // C++17: 错误
              // C++20: ok(浮点非类型模板参数)
```

C++17 的 `auto` NTTP 支持整型、枚举、指针、引用、`nullptr_t`, **不支持浮点**. C++20 放宽了这条

### 类类型需要 C++20

C++17 也**不支持**类类型作为非类型模板参数(哪怕有 `constexpr` 构造函数)。C++20 引入「结构化类型」概念后才允许, 类类型需满足结构化类型规则：是字面值类，基类及非静态数据成员 public、非 mutable，相关类型递归满足 structural 条件等；“能结构化绑定”不能替代这个定义

### 指针参数必须指向具有静态存储期的对象

<!-- cpp-check: std=c++17 expect=pass -->
```cpp
template<auto* P> struct S {};
static int global = 1;
S<&global> ok;
int main() {
    int local = 1; // 函数体内才是自动存储期
    // S<&local> bad; // 错误：自动存储期对象不能作为这里的指针模板实参
    (void)local;
}
```

模板参数是程序实体的一部分, 必须保证在所有实例化点都有效, 所以只接受静态存储期对象

### auto NTTP 也会做类型推导

`Fixed<42>` 推导出 `int`, `Fixed<42LL>` 推导出 `long long` —— 这是两个不同的实例化, 不要以为是同一个. 需要固定类型时, 显式转换实参: `Fixed<static_cast<long long>(42)>`

### 与 constexpr 变量的关系

```cpp
constexpr int n = 5;
Fixed<n> f;      // ok
```

`constexpr` 变量可以作为 `auto` NTTP 的实参, 类型由变量本身的类型决定

## 四、练习代码

### 练习代码主题

- 0 - [auto NTTP — 整型 / 字符 / 枚举值的类型保留](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/06-auto-nttp/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker auto-nttp
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++17(非类型模板参数支持 `auto`)
> **后续优化**:
> - **C++20**:支持浮点非类型模板参数
> - **C++20**:支持结构化类型的类作为非类型模板参数
> - **C++20**:支持字符串字面量作模板参数(`fixed_string` 技巧)
>
> **教学提示**:本课练习只触及 C++17 支持的部分; 浮点与类类型参数属于 C++20 范畴

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
