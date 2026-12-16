<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./04-variable-templates.html
[English]: ../en/cpp14/04-variable-templates.html

# 变量模板 - variable templates

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

变量模板是 C++14 引入的语法: `template<typename T> constexpr T name = ...;`, 让**一个变量**按类型参数化, 每组模板实参对应一个特化；变量模板也可以声明可修改的变量. 它补上了「函数模板和类模板都有了, 变量却没有模板」这个空缺

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/variable_template) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/04-variable-templates.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/04-variable-templates/0.cpp) |  |

**为什么引入?**

- C++11 想表达「按类型参数化的常量」, 只能用一个 `struct` 包一个 `static constexpr` 成员, 使用时还得写 `::value`
- 类型萃取(traits)全部是这个模式, 于是整个标准库充满了 `xxx_traits<T>::value` 这种噪音
- 需要一种「直接就是一个值」的按类型参数化形式

**和「模板类 + 静态成员」的区别?**

- `std::is_same<int, int>::value` —— 需要实例化一个类, 再访问静态成员
- `std::is_same_v<int, int>` —— 就是一个变量模板, 直接用
- 两者语义相同, 但后者在表达式里短得多, 也更接近「它本来就是一个布尔值」的直觉

## 一、基础用法和场景

### 声明与使用

<!-- cpp-check: std=c++14 reject=c++11 headers=type_traits -->
```cpp
template<typename T>
constexpr T pi = static_cast<T>(3.14159265358979323846);

double d = pi<double>;     // 3.14159...
float  f = pi<float>;      // 精度较低的那一份
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(pi<double>), const double>::value, "typed constant");
static_assert(pi<int> == 3, "independent specialization");
-->

每种类型实参实例化出**一个独立的常量**, `pi<float>` 和 `pi<double>` 是两个不同的对象, 各自有自己的精度

### 变量模板没有实参推导

变量模板不是函数, 没有「从实参推导类型」这回事, 必须显式写出类型实参:

```cpp
template<typename T>
constexpr T zero = T{};

auto a = zero<int>;     // ok
// auto b = zero;       // error: 无法推导
```

这一点和类模板的 `CTAD` 不同, 变量模板始终需要显式 `<...>`

### 参与编译期计算

既然可以是 `constexpr`, 变量模板就能直接用于 `static_assert`、数组长度、模板实参等编译期上下文:

```cpp
template<typename T>
constexpr T pi = static_cast<T>(3.141592653589793);

constexpr double area = pi<double> * 2.0 * 2.0;
static_assert(area > 12.5);
```

### std::xxx_v: 标准库的广泛应用

变量模板语法始于 C++14；下列标准库类型萃取的 `_v` 便捷变量模板始于 **C++17**:

```cpp
std::is_integral_v<int>        // true
std::is_integral_v<double>     // false
std::is_same_v<int, int>       // true
std::is_pointer_v<int*>        // true
```

这些标准库 `_v` 从引入时就使用 inline constexpr。C++14 可自行定义变量模板，或继续使用 std::is_integral<T>::value。

### 配合模板参数包

变量模板也可以带参数包。以下简写同时使用 C++17 的 `_v` 和折叠表达式，最低版本是 C++17:

```cpp
template<typename... Ts>
constexpr bool all_integral = (std::is_integral_v<Ts> && ...);

all_integral<int, char, long>   // true
all_integral<int, double>       // false
```

这在小工具代码里非常实用 —— 一行声明就得到一个新的编译期判断

## 二、真实案例 - STL 中的变量模板

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/type_traits`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/type_traits));`_STD` 等为库内部宏, 阅读时可忽略

### 用变量模板实现「是否某个模板的特化」

标准库内部需要判断「类型 `_Type` 是否是某个模板的特化」。用模板类 + 偏特化可以做到, 但调用处要写 `::value`; 于是标准库自己先定义一个变量模板, 再让模板类去复用它:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
template <class _Type, template <class...> class _Template>
constexpr bool _Is_specialization_v = false;   // 默认: 不是特化
template <template <class...> class _Template, class... _Types>
constexpr bool _Is_specialization_v<_Template<_Types...>, _Template> = true;  // 偏特化: 是

template <class _Type, template <class...> class _Template>
struct _Is_specialization : bool_constant<_Is_specialization_v<_Type, _Template>> {};
```

注意这里的层次: **变量模板承载真正的逻辑**(用偏特化区分两种情况), 而模板类 `_Is_specialization` 只是把它包了一层 `bool_constant`. 这正是 C++14 之后标准库的普遍写法 —— 值本身用变量模板, 需要类型时再包一层

> 小结: 变量模板不是「语法糖」那么简单, 它让「编译期的值」成为一等公民. 标准库的 `_v` 家族、以及上面的偏特化技巧, 都建立在这个能力之上

## 三、注意事项

### 不同模板实参可以产生不同对象

每个类型实参对应一个**独立的实例**, 它们不共享存储:

```cpp
template<typename T>
T value = T{};

value<int> = 1;
value<double> = 2.5;
```

`value<int>` 和 `value<double>` 是两个不同对象. 如果模板参数是引用或指针, 它们仍然各自独立

### 头文件定义与 inline

C++14 已允许满足 ODR 条件的变量模板主模板/偏特化定义出现在多个翻译单元中，不能把普通变量的重复定义规则直接套到模板隐式实例化上。显式特化需要单独分析；const 变量模板的链接性还涉及 CWG 2387 等缺陷修正和实现支持。

C++17 可写 `template<class T> inline constexpr T pi = T(3.14);`，明确共享实体的意图。判断是否需要 inline，应区分普通变量、模板、显式特化、内部链接及是否要求跨翻译单元地址一致，见[规则与版本速查](../base/language-rules.md)。

### 不能用作模板模板参数

变量模板无法作为模板模板参数传递 —— 只有类模板和别名模板可以。这是一条语言限制, 遇到时需要改写成类模板

### 与静态成员的分工

| 需求 | 用法 |
| --- | --- |
| 只要一个编译期的值 | 变量模板 `xxx_v<T>` |
| 既要值又要类型 | 类模板 + 静态成员, 或用 `bool_constant` |
| 需要在多个 TU 间共享单一对象 | `inline` 变量模板 |

## 四、练习代码

### 练习代码主题

- 0 - [变量模板 — 按类型参数化的常量 / _v 系列](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/04-variable-templates/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker variable-templates
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++14
> **后续优化**:
> - **C++17**:引入 inline 变量，并将类型萃取 `_v` 便捷变量模板加入标准库(详见 [内联变量](../cpp17/02-inline-variables.md))
>
> **教学提示**:本课练习以 c++23 编译, `_v` 系列已是 `inline constexpr`; 但语法形态与 C++14 完全一致

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
