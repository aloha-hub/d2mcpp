<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./04-ctad.html
[English]: ../en/cpp17/04-ctad.html

# 类模板实参推导 - CTAD

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

CTAD(Class Template Argument Deduction)是 C++17 引入的规则: 用类模板构造对象时可以**省略模板实参列表**, 编译器从构造函数实参推导出模板参数. 函数模板一直有这个能力, 类模板直到 C++17 才有

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/class_template_argument_deduction) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/04-ctad.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/04-ctad/0.cpp) |  |

**为什么引入?**

- `std::vector<int> v {1, 2, 3};` 里的 `<int>` 是纯冗余 —— 从 `1, 2, 3` 就能看出来
- `std::pair<int, std::string> p {1, "a"};` 的类型信息在实参里已经完整存在
- `std::make_pair` / `std::make_tuple` 这一整族工厂函数, 可以借助函数模板推导类型；CTAD 提供另一种写法，但 make_pair/make_tuple 还有 reference_wrapper 解包等语义差异

**和 make_xxx 函数的区别?**

- `std::make_pair(1, 2.5)` —— 借助函数模板推导, 返回 `pair<int, double>`
- `std::pair p { 1, 2.5 }` —— 直接构造, 结果相同, 少一层函数调用
- CTAD 是**语言特性**, 对所有类模板生效; `make_xxx` 是标准库逐个手工提供的

## 一、基础用法和场景

### 标准库容器

```cpp
// C++14
std::vector<int> v1 { 1, 2, 3 };
std::pair<int, double> p1 { 1, 2.5 };

// C++17
std::vector v2 { 1, 2, 3 };      // vector<int>
std::pair   p2 { 1, 2.5 };       // pair<int, double>
```

注意 `std::vector v{...}` 要求编译器知道 `vector` 是类模板 —— 这由头文件提供, 不需要额外写什么

### 自定义类模板

只要构造函数能让编译器推出模板参数, 就可以省略:

<!-- cpp-check: std=c++17 reject=c++14 headers=type_traits -->
```cpp
template<typename T>
struct Box {
    T value;
    Box(T v) : value(v) {} // C++17：由这个构造函数生成推导指引
};

Box b1 { 42 };      // Box<int>
Box b2 { 3.14 };    // Box<double>
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(b1), Box<int>>::value, "constructor deduction");
static_assert(std::is_same<decltype(b2), Box<double>>::value, "independent deduction");
-->

这里使用由 Box(T) 隐式生成的推导指引。若删掉构造函数成为纯聚合，C++17 需要手写 template<class T> Box(T) -> Box<T>;；C++20 才加入自动聚合推导。

### 推导指引: 手写规则

当隐式推导不够用时, 可以显式写推导指引(deduction guide):

```cpp
template<typename T>
struct Wrapper {
    T value;
    Wrapper(T v) : value(v) {}
};

// 推导指引: 从 const char* 推导出 std::string, 而不是 const char*
Wrapper(const char*) -> Wrapper<std::string>;

Wrapper w { "hello" };   // Wrapper<std::string>
```

没有这条指引时, `Wrapper w{"hello"}` 会推导成 `Wrapper<const char*>`, 行为完全不同

### 与结构化绑定配合

CTAD 让「就地构造 + 立即解构」非常自然:

```cpp
auto [id, name] = std::pair { 42, std::string("momo") };
```

不需要先声明一个带模板实参的变量

### 容器适配器

```cpp
std::vector<int> v { 3, 1, 2 };

// C++17 起
std::stack s { v };              // 需要推导指引
```

标准库为 `stack` / `queue` / `priority_queue` 都提供了从底层容器推导的指引, 但**从迭代器范围推导**的指引在 C++23 才补齐, 使用前值得留意标准版本

## 二、真实案例 - STL 中的推导指引

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector) 与 [`stl/inc/array`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/array));`_EXPORT_STD` / `_Iter_value_t` 等为库内部宏与别名, 阅读时可忽略

### vector 从迭代器范围推导

```cpp
// MSVC STL · stl/inc/vector (有删节)
vector(_Iter, _Iter, _Alloc = _Alloc()) -> vector<_Iter_value_t<_Iter>, _Alloc>;
```

这条指引让 `std::vector v(first, last)` 能推导出元素类型 —— 元素类型来自迭代器的 `value_type`, 而不是迭代器本身. 手写这一行并不直观, 所以标准库必须显式提供

### array 从元素列表推导长度

```cpp
// MSVC STL · stl/inc/array (有删节)
array(_First, _Rest...) -> array<typename _Enforce_same<_First, _Rest...>::type, 1 + sizeof...(_Rest)>;
```

这条最有趣: 元素类型由 `_Enforce_same` 保证「所有参数同类型」, 而**数组长度**由参数个数 `1 + sizeof...(_Rest)` 算出. 这让 `std::array a { 1, 2, 3 };` 得到 `array<int, 3>` —— 在 C++17 之前这是写不出来的

> 小结: 推导指引让「类型信息藏在实参里」的类模板真正可用. 标准库为每个容器都手写了指引, 而这些指引的存在本身就是 CTAD 价值的证明

## 三、注意事项

### 推导只来自构造函数实参

CTAD 不会「从赋值目标反推」:

```cpp
std::vector<int> v;
auto w = v;              // w 是 vector<int>, 这是拷贝, 不涉及 CTAD

// auto x = std::vector{1, 2};   // 这里发生 CTAD → vector<int>
```

`std::vector v{...}` 必须有构造实参才能推导; 空括号 `std::vector v{}` 无法推导, 是错误

### 字符串字面量推导成 const char*

```cpp
std::pair p { "hello", 1 };          // pair<const char*, int>
std::pair q { std::string("hello"), 1 };  // pair<std::string, int>
```

这是一处高频陷阱。想要 `std::string`, 显式构造或者用 `"..."s` 后缀

### 推导结果可能与直觉不同

`std::vector v { 1, 2, 3 }` 是 `vector<int>`, 但 `std::vector v { v2 }` 呢? 这里的实参是容器本身, 走的是**拷贝构造**, 得到与原容器相同的类型。CTAD 在「一个实参」的场景下尤其容易和拷贝构造混淆

### 不能用于函数参数

CTAD 只适用于**构造对象**的场景, 不能用来推导函数参数类型:

```cpp
void f(std::vector v);   // error: 函数参数不能用 CTAD
```

函数参数需要用 `auto` 模板参数, 或者显式写类型

### 别为了省字牺牲可读性

`std::vector v{...}` 在类型显而易见时很好读; 但在类型复杂的嵌套模板里, 省略后读者得自己反推。团队规范里通常会约定: 类型一目了然的用 CTAD, 否则显式写

## 四、练习代码

### 练习代码主题

- 0 - [CTAD — 容器 / pair / 自定义类模板](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/04-ctad/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker ctad
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
