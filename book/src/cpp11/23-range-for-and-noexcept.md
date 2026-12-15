<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./23-range-for-and-noexcept.html
[English]: ../en/cpp11/23-range-for-and-noexcept.html

# 范围 for 与 noexcept

两个 C++11 特性放在一章, 因为它们都属于「写起来更省事、读起来更清楚」的语言改进: **范围 for**把遍历容器从迭代器三件套变成一个循环, **noexcept** 让「这个函数不抛异常」成为可声明、可查询的类型信息

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/range-for) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/23-range-for-and-noexcept.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/23-range-for-and-noexcept/0.cpp) |  |

**为什么引入?**

- 遍历容器的代码 `for (it = v.begin(); it != v.end(); ++it)` 有三处重复了「迭代」这件事, 只有一处是真正的逻辑
- 「函数会不会抛异常」在 C++11 之前只能靠注释约定, 编译器无法利用这条信息优化
- 移动语义需要知道「移动构造函数是否 noexcept」才能安全地在容器扩容时使用

**和 C++98 的写法区别?**

| 需求 | C++98 | C++11 |
| --- | --- | --- |
| 遍历 | 手写 begin/end/++ | `for (auto x : c)` |
| 不抛异常声明 | `throw()` | `noexcept` |
| 编译期查询 | 无 | `noexcept(expr)` |

## 一、范围 for

### 三种写法

```cpp
std::vector<int> v { 1, 2, 3 };

// 1. 拷贝: 修改 x 不影响容器
for (auto x : v) { use(x); }

// 2. 引用: 可以修改容器元素
for (auto& y : v) { y *= 10; }

// 3. const 引用: 只读且不拷贝(推荐用于大对象)
for (const auto& z : v) { read(z); }
```

三条都省掉了 `v.begin()` / `v.end()` / `++it`

### 等价展开

范围 for 的语义是确定的, 大致等价于:

```cpp
for (auto x : v) { body; }

// 等价于
{
    auto&& __range = v;
    auto __begin = __range.begin();
    auto __end   = __range.end();
    for (; __begin != __end; ++__begin) {
        auto x = *__begin;
        body;
    }
}
```

知道这个展开有助于理解两件事: 为什么 `auto&&` 绑住了容器, 以及为什么 `begin()`/`end()` 必须是同一类型(早期标准的要求)

### 适用于所有可迭代对象

```cpp
int arr[3] { 7, 8, 9 };                  // 原生数组
std::vector<int> v { 1, 2 };             // 容器
std::initializer_list<int> il { 1, 2 };  // 初始化列表
std::string s = "abc";                   // 字符串(按 char 遍历)
```

只要类型提供了 `begin()` / `end()`, 就能用范围 for —— 这也是「自定义类型支持范围 for」的方法

### 让自定义类型支持范围 for

```cpp
struct Range {
    int data[4] { 1, 2, 3, 4 };

    int* begin() { return data; }
    int* end()   { return data + 4; }
};

for (auto x : Range{}) { }   // ok
```

## 二、noexcept

### 声明「不抛异常」

```cpp
void may_throw();            // 可能抛
void never_throws() noexcept; // 承诺不抛
```

如果 `noexcept` 函数真的抛出了异常, 程序会调用 `std::terminate` 直接终止 —— 所以这个承诺必须当真

### noexcept 运算符: 编译期查询

```cpp
static_assert(noexcept(never_throws()), "never_throws 是 noexcept");
static_assert(!noexcept(may_throw()),  "may_throw 不是");
```

`noexcept(expr)` 是一个**编译期布尔值**, 在泛型代码里非常有用 —— 可以根据「下一层是否 noexcept」来决定自己是否 noexcept

### 条件 noexcept

```cpp
template<typename T>
void wrapper(T&& x) noexcept(noexcept(process(std::forward<T>(x)))) {
    process(std::forward<T>(x));
}
```

这里外层的 `noexcept(...)` 是**声明**, 括号里的 `noexcept(...)` 是**运算符**。含义: 「当且仅当 `process` 不抛时, 我也不抛」

### 为什么移动语义需要它

`std::vector` 扩容时要决定「用移动还是拷贝」搬元素。只有在移动构造函数是 `noexcept` 时, 才能安全地用移动 —— 否则搬到一半抛异常会留下半残的容器:

```cpp
struct Good {
    Good(Good&&) noexcept;      // 移动可安全使用
};

struct Bad {
    Bad(Bad&&);                 // 可能抛 → vector 扩容时退回复制
};
```

`std::move_if_noexcept` 就是做这个判断的工具。**写移动构造函数时加 noexcept 是良好习惯**, 否则容器不会真的用你的移动

### 析构函数

析构函数默认就是 `noexcept` 的(除非显式声明 `noexcept(false)`)。析构中抛异常几乎总是错误 —— 如果正在栈展开(已有异常在传播), 再抛一个就是双重异常, 直接 `terminate`

## 三、真实案例 - STL 中的范围 for 与 noexcept

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/vector));`_CONSTEXPR20` 等为库内部宏, 阅读时可忽略

### 循环里只写真正要做的事

`vector<bool>` 的 `flip()` 要把每一位取反, 范围 for 让循环体只剩「取反」这一件事:

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 void flip() noexcept { // toggle all elements
    for (auto& _Elem : this->_Myvec) {
        _Elem = ~_Elem;
    }

    _Trim(this->_Mysize);
}
```

注意 `auto&` —— 必须用引用, 否则改的是副本。这是范围 for 最需要注意的选择: 想修改就用 `auto&`, 只读就用 `const auto&`

### noexcept 作为容器的类型契约

`vector` 的默认构造声明了条件 noexcept: 只在元素类型能 nothrow 默认构造时, 它才 noexcept:

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 vector() noexcept(is_nothrow_default_constructible_v<_Alty>) : _Mypair(_Zero_then_variadic_args_t{}) {
```

这种「条件 noexcept」在标准库里随处可见。它让容器可以把自己的 noexcept 属性**精确地传播**给使用者 —— 上层代码的 `noexcept` 判断才能得出正确结论

同理, `vector` 的移动赋值也这样声明:

```cpp
// MSVC STL · stl/inc/vector (有删节)
noexcept(is_nothrow_move_assignable_v<value_type>) /* strengthened */ {
```

`/* strengthened */` 是标准库的注释, 表示「标准只要求最弱保证, 这里给出了更强的承诺」—— 这正体现了 noexcept 是**接口契约**的一部分

> 小结: 范围 for 把「怎么迭代」从业务代码里彻底移除; noexcept 把「会不会抛」从注释变成了类型系统能吃的信息. 前者服务于可读性, 后者服务于正确性与性能

## 四、注意事项

### 范围 for 里不要修改容器结构

```cpp
std::vector<int> v { 1, 2, 3 };

for (auto x : v) {
    // v.push_back(x);    // 未定义行为: 迭代器失效
}
```

范围 for 内部持有 `begin`/`end`, 遍历中增删元素会让它们失效。需要增删时用索引循环或先收集再改

### auto vs const auto& 的性能差异

```cpp
std::vector<std::string> big;

for (auto s : big) { }          // 每个元素拷一份 string —— 昂贵
for (const auto& s : big) { }   // 只读引用 —— 无拷贝
```

对小类型(int、指针)按值遍历反而可能更快(避免解引用); 对大对象一律用 `const auto&`

### noexcept 是承诺, 违反就 terminate

```cpp
void f() noexcept {
    throw std::runtime_error("oops");   // 直接 terminate, 不会传播
}
```

`noexcept` 函数内部抛出的异常不会被调用方捕获 —— 程序直接终止。所以只在**确实不会抛**时标注它

### 不要滥标 noexcept

标了 `noexcept` 的函数以后想改变(比如内部改成会抛), 是 ABI/API 破坏性变更。且它影响重载决议 —— 某些模板会根据 noexcept 选择不同实现。只在确定时标注

### C++17 起 noexcept 进入函数类型

C++17 之前 `noexcept` 不属于函数类型, 两个只差 noexcept 的函数指针可以混用; C++17 之后它们是不同类型。这一变化偶尔会导致迁移代码编译失败

## 五、练习代码

### 练习代码主题

- 0 - [范围 for 与 noexcept — 三种遍历写法 / noexcept 运算符](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/23-range-for-and-noexcept/0.cpp)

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
d2x checker range-for-and-noexcept
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11
> **后续优化**:
> - **C++14**:范围 for 内部对 `auto&&` 的推导细节微调
> - **C++17**:`noexcept` 成为函数类型的一部分; `begin()`/`end()` 类型不同也被允许
> - **C++20**:`std::ranges` 让范围操作更统一; `noexcept` 在 ranges 算法中广泛传播
>
> **教学提示**:本课练习以 c++23 编译, 但只使用 C++11 语义

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
