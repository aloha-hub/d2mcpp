<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./20-perfect-forwarding.html
[English]: ../en/cpp11/20-perfect-forwarding.html

# 完美转发 - perfect forwarding

完美转发解决的问题是: **写一个转发函数, 把参数原样交给下一层, 不拷贝、不改变值类别**. 这需要两个东西配合 —— 转发引用 `T&&` 和 `std::forward<T>`

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/forward) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/20-perfect-forwarding.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/20-perfect-forwarding/0.cpp) |  |

**为什么引入?**

- 包装器、工厂函数、`emplace_back` 这类「把参数转交给别处」的代码, 需要保持参数的左右值属性
- 用 `const T&` 接收会把右值降级成左值, 丢掉移动的机会
- 用 `T` 按值接收会产生额外拷贝

**和「普通右值引用」的区别?**

- `void f(int&&)` —— 纯右值引用, **只能**绑右值
- `template<typename T> void f(T&&)` —— 转发引用(万能引用), 左值右值都能绑
- 关键差别在于**是否有模板参数推导**: 只有在推导上下文里 `T&&` 才是转发引用

## 一、基础用法和场景

### 问题: 具名变量永远是左值

这是完美转发要绕过的核心障碍:

```cpp
void sink(int&)  { std::cout << "lvalue\n"; }
void sink(int&&) { std::cout << "rvalue\n"; }

template<typename T>
void relay_bad(T&& x) {
    sink(x);        // x 是具名变量 → 永远是左值
}

relay_bad(2);       // 输出 "lvalue"! 右值性丢了
```

即使传进去的是右值 `2`, 到了函数体内 `x` 是一个有名字的对象, 它就是左值。这个细节是完美转发存在的唯一理由

### 解决: std::forward 还原值类别

```cpp
template<typename T>
void relay_good(T&& x) {
    sink(std::forward<T>(x));
}

relay_good(2);      // "rvalue"
int a = 1;
relay_good(a);      // "lvalue"
```

`std::forward<T>(x)` 做的事很简单: 如果 `T` 是 `int&`, 返回 `int&`; 如果 `T` 是 `int`, 返回 `int&&`。它把「传进来时的值类别」原样还原

### 转发引用的推导规则

| 实参 | 推导出的 T | `T&&` 的实际类型 |
| --- | --- | --- |
| 左值 `int` | `int&` | `int&`(引用折叠) |
| 右值 `int` | `int` | `int&&` |

这条规则靠**引用折叠**: `int& &&` 折叠成 `int&`。所以 `T&&` 在 `T = int&` 时变成 `int&`, 从而能绑左值

### auto&& 同样是转发引用

```cpp
int a = 1;

auto&& r1 = a;      // int&
auto&& r2 = 2;      // int&&
```

`auto&&` 与 `T&&` 遵循同一套推导规则, 在泛型代码里经常用来「绑住任意值类别」

### 典型应用: emplace 系列

```cpp
std::vector<std::string> v;

std::string s = "hello";
v.emplace_back(s);              // 拷贝构造
v.emplace_back(std::move(s));   // 移动构造
v.emplace_back("literal");      // 直接构造
```

`emplace_back` 就是完美转发的典型用户: 它把任意参数原样转发给 `std::string` 的构造函数, 中间不做任何多余拷贝

## 二、真实案例 - STL 中的完美转发

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/type_traits`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits));`_NODISCARD` / `_MSVC_INTRINSIC` 为库内部宏, 阅读时可忽略

### std::forward 本身就只有三行

完美转发的整个机制, 在标准库里就是这两个重载。第一个处理左值, 第二个处理右值:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
_NODISCARD _MSVC_INTRINSIC constexpr _Ty&& forward(remove_reference_t<_Ty>& _Arg) noexcept {
    return static_cast<_Ty&&>(_Arg);
}
```

注意看这个签名: 参数类型是 `remove_reference_t<_Ty>&`。这就是「接收一个具名的左值」, 而返回值是 `_Ty&&` —— 通过 `static_cast` 把值类别**强制改回** `_Ty` 记录的那个类别

关键点:

- 如果 `_Ty` 是 `int&`, 则 `_Ty&&` 折叠成 `int&` → 返回左值
- 如果 `_Ty` 是 `int`, 则 `_Ty&&` 是 `int&&` → 返回右值

整个完美转发的魔法, 就浓缩在这个 `static_cast<_Ty&&>` 里 —— 它把「函数体内具名变量必为左值」这条规则暂时打破

> 小结: `std::forward` 不是「做转换」, 而是「**还原**值类别」。它必须和转发引用一起用; 单独用 `std::forward` 而无 `T&&` 记录原始类别, 什么都还原不出来

## 三、注意事项

### 只有 T&& 才是转发引用

以下都**不是**转发引用:

```cpp
void f(int&&);                       // 纯右值引用, 非模板
template<typename T> void g(std::vector<T>&&);  // 非 T&& 形式
template<typename T> void h(const T&&);         // 有 const
```

只有**形如** `T&&`、且 `T` 是被推导的模板参数时, 才是转发引用

### 不要对同一参数 forward 两次

```cpp
template<typename T>
void bad(T&& x) {
    sink(std::forward<T>(x));
    sink(std::forward<T>(x));   // 危险: 如果是右值, 第一次已经移走了
}
```

`std::forward` 对右值的行为等价于 `std::move`。转发两次意味着可能移动两次, 第二次拿到的是已移走对象

### 别在循环里 forward

```cpp
for (auto&& x : v) {
    process(std::forward<decltype(x)>(x));
}
```

如果某次迭代 `x` 是右值引用, 转发会移动元素。循环里第一轮就把容器元素搬走, 后续迭代看到的是空壳

### 转发引用的万能性会抢走重载

`T&&` 几乎能匹配一切, 所以它比重载决议里的其他候选更容易胜出:

```cpp
template<typename T> void f(T&&);        // 万能的
void f(const std::string&);              // 更具体的

f("hello");   // 会选 T&& 版本(精确匹配), 而不是 const string&
```

这是很多「为什么我的重载没被调用」问题的根源。需要精确控制时, 用 SFINAE 或 C++20 的约束来限制 `T&&` 的接受范围

### std::move 与 std::forward 的分工

- `std::move(x)` —— **无条件**转成右值。用在「我确定之后不再需要它」
- `std::forward<T>(x)` —— **有条件**还原。用在「我不知道调用方给的是左值还是右值」

转发函数里用 `forward`, 明确要移走的局部对象用 `move`

## 四、练习代码

### 练习代码主题

- 0 - [转发引用与 std::forward — 保留值类别](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/20-perfect-forwarding/0.cpp)
- 1 - [转发引用的识别 — T&& / auto&& / 非转发引用的反例](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/20-perfect-forwarding/1.cpp)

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
d2x checker perfect-forwarding
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11(转发引用与 `std::forward`)
> **后续优化**:
> - **C++14**:泛型 lambda 让「转发参数包」在 lambda 里也成立
> - **C++17**:折叠表达式, 转发整个参数包变成 `(f(std::forward<Ts>(xs)), ...)`
> - **C++20**:约束可以限制转发引用的接受范围, 解决「万能引用抢重载」问题
>
> **教学提示**:本课前置章节是 [右值引用](./04-rvalue-references.md) 与 [移动语义](./05-move-semantics.md)

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
