<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./01-decltype-auto.html
[English]: ../en/cpp14/01-decltype-auto.html

# decltype(auto) - 保留引用的类型推导

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`decltype(auto)` 是 C++14 引入的占位类型, 它把 `decltype` 的推导规则用在 `auto` 的位置上. 解决的问题很具体: `auto` 推导时会把引用和 `const` 剥掉, 于是「返回引用的转发函数」用 `auto` 写就退化成返回拷贝

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/decltype) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/01-decltype-auto.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/01-decltype-auto/0.cpp) |  |

**适用版本与规则**

`decltype(auto)` 自 C++14 起可用。它对初始化表达式原样应用 `decltype`，不会自动添加括号：

- 未加括号的变量名或成员访问，取实体的声明类型。
- 其余表达式按值类别推导：lvalue → `T&`，xvalue → `T&&`，prvalue → `T`。
- 按值 `auto` 通常剥离引用与顶层 cv；需要引用时，也可以使用 `auto&`、`const auto&` 等写法。

## 一、基础用法和场景

### 变量与表达式的区别

<!-- cpp-check: std=c++14 headers=vector,type_traits scope=main mode=run -->
```cpp
int n = 1;
decltype(auto) value = n;   // int，按值初始化
decltype(auto) ref = (n);   // int&，n 的别名

std::vector<int> v{1, 2, 3};
auto a = v[0];             // int，拷贝元素值
decltype(auto) b = v[0];   // int&，operator[] 的调用结果是左值
b = 100;                   // 修改 v[0]
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(value), int>::value, "unparenthesized name");
static_assert(std::is_same<decltype(ref), int&>::value, "parenthesized name");
static_assert(std::is_same<decltype(b), int&>::value, "element lvalue");
return a != 1 || v[0] != 100 || &ref != &n;
-->

### 三种返回类型写法

<!-- cpp-check: std=c++14 headers=vector,type_traits,utility -->
```cpp
template<class C>
auto first_trailing(C& c) -> decltype(c[0]) { return c[0]; } // C++11

template<class C>
auto first_value(C& c) { return c[0]; }                    // C++14

template<class C>
decltype(auto) first_ref(C& c) { return c[0]; }            // C++14
```
<!-- cpp-check-after:
using V = std::vector<int>;
static_assert(std::is_same<decltype(first_trailing(std::declval<V&>())), int&>::value, "trailing reference");
static_assert(std::is_same<decltype(first_value(std::declval<V&>())), int>::value, "auto value");
static_assert(std::is_same<decltype(first_ref(std::declval<V&>())), int&>::value, "decltype(auto) reference");
-->

对于 `std::vector<int>`，第一版与第三版都返回 `int&`，可以写 `first_ref(v) = 999`，也可以写 `first_trailing(v) = 999`；中间版本返回 `int`。容器若使用代理引用，实际类型应以其接口为准。

### 括号与局部对象的生命周期

<!-- cpp-check: std=c++14 headers=string,type_traits -->
```cpp
decltype(auto) f1() { int x = 0; return x; }    // int，返回值为 0，安全
decltype(auto) f2() { int x = 0; return (x); }  // 返回局部对象的引用，悬垂

decltype(auto) make_text() {
    std::string s = "temp";
    return s; // std::string，按值返回；可能发生 NRVO 或移动
}
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(f1()), int>::value, "safe value return");
static_assert(std::is_same<decltype(make_text()), std::string>::value, "string value return");
#if __cplusplus > 202002L
static_assert(std::is_same<decltype(f2()), int&&>::value, "C++23 implicit move");
#else
static_assert(std::is_same<decltype(f2()), int&>::value, "C++14-20 local lvalue");
#endif
-->

`f2` 在 C++14/17/20 中返回 `int&`；C++23 的隐式移动规则使这里的 `(x)` 按 xvalue 处理，返回 `int&&`。两者都引用已销毁的局部对象，不能通过返回的引用访问它。编译器通常会警告；是否能编译与结果是否安全是两件事。

### 转发调用的结果

```cpp
template<class T>
decltype(auto) forward_to(T&& x) {
    return std::forward<T>(x);
}

int n = 10;
forward_to(n) = 20; // 返回 int&
std::string text = forward_to(std::string("hi")); // 在临时对象销毁前移动到 text
```

若用引用变量保存最后一个调用的结果，临时 string 的生命周期不会因转发函数返回引用而继续延长。返回类型保留引用，也要求调用方遵守被引用对象的生命周期。

## 二、真实案例 - 保留底层调用的结果

MSVC STL 的范围适配器闭包有不同 cv/ref 限定的调用运算符。以下片段取自仓库内置 [`__msvc_ranges_to.hpp`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/__msvc_ranges_to.hpp#L412-L417)：

```cpp
template <class _Ty>
    requires invocable<_Fn, _Ty, _Types&...>
constexpr decltype(auto) operator()(_Ty&& _Arg) & noexcept(
    noexcept(_Call(*this, _STD forward<_Ty>(_Arg), _Indices{}))) {
    return _Call(*this, _STD forward<_Ty>(_Arg), _Indices{});
}
```

这里的 `decltype(auto)` 保留 `_Call` 结果的类型和值类别；结果取决于底层可调用对象，并非“输入左值就一定输出左值”。片段还使用了 C++20 约束，不能作为可直接在 C++14 下编译的完整程序。

## 三、注意事项

### 直接初始化与列表初始化

```cpp
auto a(1);              // int
auto b{1};              // int，按缺陷修正后的规则
auto c = {1};           // std::initializer_list<int>
decltype(auto) d(1);    // int
decltype(auto) e{1};    // int，单元素直接列表初始化
// decltype(auto) f = {1}; // 错误：braced-init-list 无法用于这里的 decltype 推导
```

两种占位类型都不要求只用等号初始化。应区分直接列表初始化和复制列表初始化。

### 返回推导与尾置类型的边界

`decltype(auto)` 与尾置 `-> decltype(expr)` 在成功推导时可以给出相同返回类型，但模板错误处理不总等价：尾置类型中的替换失败可以参与 SFINAE；实例化函数体以推导返回类型时发生的错误通常是硬错误。需要声明与定义分离、签名约束或显式接口时，尾置返回类型仍有价值。

`auto&&` 可用于变量以及泛型 lambda 的转发形参；`decltype(auto)` 可用于变量或返回类型。按值、借用、转移所有权应由接口语义决定，不能只凭哪个写法更短选择。

## 四、练习代码

### 练习代码主题

- 0 - [保留引用 — auto 与 decltype(auto) 的差别](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/01-decltype-auto/0.cpp)
- 1 - [转发函数 — decltype(auto) 与括号规则](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/01-decltype-auto/1.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker decltype-auto
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++14
> **后续优化**:
> - **C++23**：隐式移动规则改变 return (local) 中符合条件的局部变量表达式，使本章 f2 返回 int&&；仍然悬垂。
> - 结构化绑定使用 auto / auto& 等语法，不允许将占位类型替换为 decltype(auto)。

> **教学提示**:本课练习全部以 c++23 编译, 应结合 C++23 隐式移动规则理解 return 表达式，不能把旧标准推导结果不加说明地套到练习上

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
