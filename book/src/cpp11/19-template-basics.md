<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./19-template-basics.html
[English]: ../en/cpp11/19-template-basics.html

# 模板基础与特化 - templates and specialization

模板是 C++ 泛型编程的基础: 用 `template<...>` 把**类型**变成参数, 让一份代码对多种类型生效. 本章讲清三件事: 函数模板与类模板怎么写、全特化与偏特化怎么用、编译器如何挑选最特殊的实现

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/templates) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/19-template-basics.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/19-template-basics/0.cpp) |  |

**为什么引入?**

- 没有模板时, 「对不同类型做同样的事」只能靠宏、`void*`、或者为每种类型复制一份代码
- 容器和算法要分别实现, 类型安全完全丢失
- 需要在**编译期**而不是运行期解决多态问题(静态多态), 避免虚函数的开销

**和虚函数多态的区别?**

- **虚函数(动态多态)** —— 运行期通过虚表分派, 有间接调用开销, 且要求类型有继承关系
- **模板(静态多态)** —— 编译期为每个实参类型生成一份代码, 零运行期开销, 不要求继承
- 代价是模板会导致代码膨胀(每个实例化一份), 且错误信息更难读

## 一、基础用法和场景

### 函数模板

```cpp
template<typename T>
T max_of(T a, T b) {
    return a > b ? a : b;
}

max_of(3, 7);         // T = int
max_of(2.5, 1.5);     // T = double
```

`T` 由实参**推导**出来, 调用时不需要写 `max_of<int>(3, 7)`

### 参数类型不同的情况

上面这个版本有个限制: 两个实参必须是同一类型

```cpp
// max_of(3, 2.5);    // 错误: T 无法同时是 int 和 double
max_of(3, 7);          // ok
max_of<double>(3, 2.5); // ok: 显式指定 T, 3 会被转成 double
```

想支持不同类型, 用两个模板参数:

```cpp
template<typename T1, typename T2>
auto max_of(T1 a, T2 b) -> decltype(a > b ? a : b) {
    return a > b ? a : b;
}
```

### 类模板

```cpp
template<typename T>
class Box {
    T value_;
public:
    explicit Box(T v) : value_(v) {}
    T get() const { return value_; }
    void set(T v) { value_ = v; }
};

Box<int> bi { 42 };
```

类模板**必须显式给出实参**(C++17 的 CTAD 之前), 因为编译器无法从「类型名」推导出 `T`:

```cpp
Box<int>    ok1 { 42 };
// Box      error;  // C++11/14 必须写 <int>
```

### 每个实例化是不同类型

```cpp
Box<int> a;
Box<double> b;

// a 和 b 是完全不同的类型, 不能互相赋值
```

这一点很重要: `Box<int>` 和 `Box<double>` 之间**没有任何转换关系**, 除非你自己写了转换构造函数

### 模板参数默认值

类模板可以给参数默认值, 函数模板也可以:

```cpp
template<typename T, typename Alloc = std::allocator<T>>
class MyVector { /* ... */ };

MyVector<int> v;    // 用默认分配器
```

`std::vector` 的第二个参数 `Alloc` 就是这样有默认值的

## 二、全特化与偏特化

模板允许为**特定实参**提供专用实现, 这是类型萃取(traits)的基础

### 主模板

先是通用版本, 所有类型都走它:

```cpp
template<typename T>
struct TypeName {
    static const char* name() { return "unknown"; }
};
```

### 全特化

为**一组具体实参**写专用实现, 语法是 `template<>`:

```cpp
template<>
struct TypeName<int> {
    static const char* name() { return "int"; }
};
```

### 偏特化

为一**族**实参写实现, 语法仍是 `template<typename T>`, 但参数位置写成模式:

```cpp
// 所有指针类型
template<typename T>
struct TypeName<T*> {
    static const char* name() { return "pointer"; }
};

// 所有数组类型
template<typename T, std::size_t N>
struct TypeName<T[N]> {
    static const char* name() { return "array"; }
};
```

**偏特化只属于类模板** —— 函数模板不能偏特化(可以重载)

### 匹配优先级

编译器总是选**最特殊**的那个版本:

1. 全特化——最具体
2. 偏特化——次之, 越特殊越优先
3. 主模板——兜底

```cpp
TypeName<int>::name();      // "int"      (全特化)
TypeName<int*>::name();     // "pointer"  (偏特化)
TypeName<double>::name();   // "unknown"  (主模板)
TypeName<int[3]>::name();   // "array"    (偏特化)
```

### 函数模板的「特化」其实是重载

函数模板不能偏特化, 只能全特化或者干脆重载。实践中更常见的是重载:

```cpp
template<typename T>
void print(T x) { std::cout << x; }

// 这不是特化, 是重载(非模板函数优先)
void print(const std::string& s) { std::cout << s; }
```

## 三、真实案例 - STL 中的模板特化

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/type_traits`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits));`_EXPORT_STD` / `_NODISCARD` 等为库内部宏, 阅读时可忽略

### 浮点类型萃取的全特化

标准库需要知道每种浮点类型的位布局(指数位、尾数位、各种掩码)。做法是一个类模板主版本, 再为每个具体类型全特化:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
template <>
struct _Floating_type_traits<long double> : _Floating_type_traits<double> {};
```

这里特别有意思:`long double` 的全特化**没有重新定义一遍所有常量**, 而是继承自 `double` 的版本 —— 因为在这个平台上两者布局相同。这种「全特化 + 继承」的写法在 traits 里非常常见, 既表达了「它是特例」, 又复用了已有实现

### 偏特化: 区分指针与非指针

`std::swap` 对数组有专门实现, 靠的就是偏特化 —— 参数写成 `_Ty (&)[_Size]` 这个模式, 只有数组才会匹配:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
_EXPORT_STD template <class _Ty, size_t _Size, enable_if_t<_Is_swappable<_Ty>::value, int> = 0>
_CONSTEXPR20 void swap(_Ty (&)[_Size], _Ty (&)[_Size]) noexcept(_Is_nothrow_swappable<_Ty>::value);
```

如果只有通用的 `swap(_Ty&, _Ty&)`, 数组会被退化成指针然后逐元素交换 —— 那是错的(数组不能赋值)。偏特化让「数组交换」有了正确且高效(逐元素)的实现

> 小结: 模板特化是「在泛型框架里为特例开洞」的机制. 标准库的类型萃取、`swap`、`hash`、各种 traits 全靠它 —— 没有特化, 泛型代码只能一刀切, 无法针对具体类型优化

## 四、注意事项

### 定义必须对调用点可见

模板的**定义**(不只是声明)必须在实例化点可见。所以模板通常全部写在头文件里:

```cpp
// box.h
template<typename T>
class Box {
    T value_;
public:
    Box(T v) : value_(v) {}
    T get() const { return value_; }   // 定义写在头文件
};
```

如果把成员函数定义放到 `.cpp` 里, 其他翻译单元实例化时会链接失败(找不到定义)

### 模板错误信息很长

一个小的类型错误往往引发几十行报错, 因为编译器要把整个实例化链打印出来。读模板报错的经验:

- 从**最上面**的错误看起, 那通常是根源
- 找到「required from here」之前的最后一行, 那是真正出错的位置
- `static_assert` 的自定义消息往往最有用

### 全特化必须在主模板之后

全特化声明必须出现在主模板之后、且在任何可能导致隐式实例化的使用之前:

```cpp
template<typename T> struct X;        // 主模板声明
template<> struct X<int> { };         // 全特化
X<int> a;                             // 使用 —— 必须在特化之后
```

### 偏特化不能用于函数模板

```cpp
template<typename T> void f(T);
// template<typename T> void f(T*);   // 这不是偏特化, 是重载
```

函数模板只能全特化或重载。这是语言规则, 也是为什么 SFINAE 在 C++11 里那么重要 —— 想按条件筛选函数, 只能靠重载 + SFINAE

### 模板不产生运行期开销, 但会膨胀代码

每个不同的实参组合都会生成一份独立代码。`Box<int>` 和 `Box<double>` 是两份完全独立的机器码。大量不同类型实例化同一个模板会显著增加二进制体积

## 五、练习代码

### 练习代码主题

- 0 - [函数模板与类模板 — 推导 / 显式实参 / 实例化](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/19-template-basics/0.cpp)
- 1 - [全特化与偏特化 — template<> / 指针偏特化 / 匹配优先级](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/19-template-basics/1.cpp)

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
d2x checker template-basics
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++98(模板); 可变参数模板与别名模板为 C++11
> **后续优化**:
> - **C++11**:可变参数模板, 见 [可变参数模板](./15-variadic-templates.md); 别名模板 `using`, 见 [using 类型别名](./14-type-alias.md)
> - **C++11**:`extern template` 显式实例化声明, 抑制重复实例化
> - **C++14**:变量模板, 见 [变量模板](../cpp14/04-variable-templates.md)
> - **C++17**:类模板实参推导(CTAD), 见 [CTAD](../cpp17/04-ctad.md)
> - **C++20**:概念(concepts)与约束, 让模板的错误信息与约束表达大幅改善
>
> **教学提示**:本课不涉及 SFINAE 与完美转发, 那两者各自成章 —— 见 [SFINAE](./21-sfinae.md) 与 [完美转发](./20-perfect-forwarding.md)

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
