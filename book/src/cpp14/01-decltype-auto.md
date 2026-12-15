<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./01-decltype-auto.html
[English]: ../en/cpp14/01-decltype-auto.html

# decltype(auto) - 保留引用的类型推导

`decltype(auto)` 是 C++14 引入的占位类型, 它把 `decltype` 的推导规则用在 `auto` 的位置上. 解决的问题很具体: `auto` 推导时会把引用和 `const` 剥掉, 于是「返回引用的转发函数」用 `auto` 写就退化成返回拷贝

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/decltype) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/01-decltype-auto.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/01-decltype-auto/0.cpp) |  |

**为什么引入?**

- C++11 的 `auto` 按值推导, 引用和顶层 `const` 都会被丢弃, 想保留只能手写完整类型
- 完美转发函数必须把参数的引用性原样传回调用方, 用 `auto` 做返回类型做不到
- 泛型代码里经常「不知道返回类型, 但必须保留引用」, 需要一种既能推导又保留引用的写法

**和 auto 的区别?**

- `auto x = expr;` —— 按 `template<typename T> void f(T)` 的规则推导: 剥引用、剥顶层 const
- `decltype(auto) x = expr;` —— 按 `decltype(expr)` 的规则: 表达式是左值就得到引用, 是 `const` 就保留
- 两者都必须用 `=` 初始化, 都不能用 `{ }`

## 一、基础用法和场景

### auto 会丢掉引用

```cpp
std::vector<int> v { 1, 2, 3 };

auto a = v[0];      // a 是 int —— v[0] 的拷贝
a = 100;            // v[0] 仍然是 1

decltype(auto) b = v[0];   // b 是 int& —— 直接是 v[0] 的引用
b = 100;                   // v[0] 变成 100
```

这一条是 `decltype(auto)` 最核心的价值: 它让「声明一个变量, 但语义上仍然是那个对象」变得可以一行写出来

### 函数返回类型: 转发函数的必需品

```cpp
template<typename Container>
auto first(Container& c) -> decltype(c[0]) {   // C++11 写法
    return c[0];
}

template<typename Container>
auto first(Container& c) {                     // C++14 auto 推导: 会退化成值
    return c[0];
}

template<typename Container>
decltype(auto) first(Container& c) {           // C++14: 保留引用
    return c[0];
}
```

三者的区别在于返回类型是 `int` 还是 `int&`. 只有第三版能让 `first(v) = 999;` 编译通过

### 完美转发

`decltype(auto)` 与 `auto&&` 组合是完美转发的固定套路:

```cpp
template<typename T>
decltype(auto) forward_to(T&& x) {
    return std::forward<T>(x);
}

int n = 10;
forward_to(n) = 20;                       // 传左值 → 返回 int&
std::string s = forward_to(std::string("hi"));  // 传右值 → 返回 string&&
```

如果把返回类型换成 `auto`, `forward_to(n) = 20;` 立刻编译失败 —— 因为它返回的是一个临时拷贝, 不能赋值

### 括号规则: decltype(名字) 与 decltype((名字))

这是 `decltype` 本身最容易记错的地方, 也是 `decltype(auto)` 容易翻车的地方:

```cpp
int i = 1;

decltype(i)    // int   —— 不带括号: 得到「声明时的类型」
decltype((i))  // int&  —— 带括号: 得到「表达式的类型」, 变量是左值所以是引用
```

`decltype(auto)` 用的是后者。所以函数体里 `return x;` 和 `return (x);` 会得到不同结果:

```cpp
decltype(auto) f1() { int x = 0; return x; }    // int  —— 返回拷贝(悬垂, 但类型是 int)
decltype(auto) f2() { int x = 0; return (x); }  // int& —— 返回引用(悬垂引用!)
```

`f2` 返回了局部变量的引用, 是典型的悬垂引用。这提醒我们: `decltype(auto)` 保留了引用性, 也就保留了「返回局部变量引用」的风险, 编译器不会拦你

## 二、真实案例 - STL 中的 decltype(auto)

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/__msvc_ranges_to.hpp`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/__msvc_ranges_to.hpp));`_NODISCARD` 等为库内部宏, 阅读时可忽略

### 视图适配器的 operator() 必须保留引用性

`ranges` 的视图适配器把元素原样往下传, 参数是转发引用, 返回值也必须保持同样的值类别。用 `auto` 会把引用剥成拷贝, 这在这里是不可接受的:

```cpp
// MSVC STL · stl/inc/__msvc_ranges_to.hpp (有删节)
_NODISCARD constexpr decltype(auto) operator()(_Ty&& _Val) & noexcept(
    noexcept(_Range._Fn(static_cast<_Ty&>(_Val)))) {
    return _Range._Fn(static_cast<_Ty&>(_Val));
}
```

标准库对 `&` / `const&` / `&&` / `const&&` 四种限定各写一份, 每份的返回类型都是 `decltype(auto)` —— 因为只有它才能保证「传进来的是左值, 传出去的也是左值」. 这正是本章 `## 一` 里转发函数示例的工业级形态

> 小结: `decltype(auto)` 的存在意义就是「推导但不丢信息」。标准库但凡涉及转发, 都会用它; 而普通业务代码里, 它主要出现在返回容器元素引用、以及各种 getter / 访问器上

## 三、注意事项

### 不能列表初始化

```cpp
decltype(auto) x { 1 };   // error: decltype(auto) 不能用 {}
decltype(auto) x = 1;     // ok
```

原因是 `decltype(auto)` 的语义完全由初始化表达式决定, 而列表初始化没有「表达式」可供 `decltype` 分析

### 悬垂引用风险比 auto 高

`decltype(auto)` 会保留引用, 也就意味着它可能保留一个「本该被拷贝」的引用。函数返回局部变量、返回临时对象的成员时, 用 `decltype(auto)` 就会产生悬垂引用

```cpp
decltype(auto) bad() {
    std::string s = "temp";
    return s;        // 返回 std::string&, 指向已销毁的局部变量
}
```

经验法则: 只有当**确实需要引用语义**时才用 `decltype(auto)`; 只是想省掉写类型, 用 `auto`

### 与 auto&& 的分工

- `auto&&` 用于**参数**位置, 配合 `std::forward` 实现完美转发
- `decltype(auto)` 用于**返回类型 / 变量声明**位置, 把引用性带出来

两者经常一起出现, 但职责不同, 不要互相替代

### 在 C++14 中它是唯一的办法

C++11 里要实现同样的效果, 只能写 `-> decltype(expr)` 尾置返回类型:

```cpp
template<typename T>
auto forward_to(T&& x) -> decltype(std::forward<T>(x)) {
    return std::forward<T>(x);
}
```

C++14 的 `decltype(auto)` 让这段变成 `decltype(auto)` 一个词. 两者语义等价, 新代码优先用 `decltype(auto)`

## 四、练习代码

### 练习代码主题

- 0 - [保留引用 — auto 与 decltype(auto) 的差别](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/01-decltype-auto/0.cpp)
- 1 - [转发函数 — decltype(auto) 与括号规则](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/01-decltype-auto/1.cpp)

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
d2x checker decltype-auto
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++14
> **后续优化**:
> - **C++17**:`decltype(auto)` 可用于结构化绑定(`auto [a, b] = ...`), 见 [结构化绑定](../cpp17/00-structured-bindings.md)
> - **C++20**:约束简写函数模板(`void f(Concept auto x)`)让 `decltype(auto)` 可用于更简洁的泛型签名
>
> **教学提示**:本课练习全部以 c++23 编译, 但教学中强调的是 C++14 引入的推导规则本身 —— 该规则至今未变

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
