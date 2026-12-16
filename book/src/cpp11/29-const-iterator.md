<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./29-const-iterator.html
[English]: ../en/cpp11/29-const-iterator.html

# 优先使用 const_iterator - prefer const_iterator

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`const_iterator` 是指向常量的迭代器: 它能遍历容器, 但不能修改元素. 「能加 `const` 就加」这条原则对迭代器同样适用 —— 只是这件事在 C++98 里很难做, 到了 C++11 才真正变得实用

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/iterator) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/29-const-iterator.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/29-const-iterator/0.cpp) |  |

**为什么 C++98 里大家不用它?**

两件事让它不实用:

1. **不好拿**: 非 const 容器没有 `cbegin()`, 只能靠 `static_cast<const_iterator>(v.begin())` 这类别扭写法
2. **不好用**: `insert` / `erase` 只接受 `iterator`, 不接受 `const_iterator`

于是 C++98 的程序员就放弃了这条原则。C++11 把两个问题都解决了

**C++11 的两个关键改进**

| 问题 | C++11 的解法 |
| --- | --- |
| 从非 const 容器拿 const_iterator | 新增成员 `cbegin()` / `cend()` |
| `insert` 不接受 const_iterator | 成员函数改为接受 `const_iterator` |

## 一、基本用法

### 用 cbegin / cend

<!-- cpp-check: std=c++11 headers=vector,algorithm,type_traits scope=main mode=run -->
```cpp
std::vector<int> values { 1983, 2003, 2011 };

auto it = std::find(values.cbegin(), values.cend(), 2003);

*it;          // 2003
// *it = 9999;   // 错误: const_iterator 不能修改元素
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(it), std::vector<int>::const_iterator>::value, "const iterator");
return it == values.cend() || *it != 2003;
-->

注意 `values` 是**非 const** 的, 但我们依然可以直接拿到 `const_iterator` —— C++98 也可用 vector<int>::const_iterator it = values.begin();，C++11 的成员 cbegin 让表达只读意图更直接

### 类型层面确认

```cpp
static_assert(std::is_same_v<decltype(values.cbegin()),
                             std::vector<int>::const_iterator>);
```

### insert 接受 const_iterator

```cpp
auto it = std::find(values.cbegin(), values.cend(), 2003);
values.insert(it, 1998);      // C++11: 直接传, 不需要转换
```

C++98 里这一行必须先把 `const_iterator` 转成 `iterator`, 而**标准并不保证这种转换存在**

### 好处: 编译期挡住误改

用 `iterator` 时, 任何 `*it = ...` 都能编译通过。用 `const_iterator` 时, 编译器会直接拦下:

```cpp
auto it = values.cbegin();
// *it = 9999;    // error: assignment of read-only location
```

这比「靠代码评审发现」可靠得多 —— 它把「我只是要读」这个意图变成了类型约束

## 二、泛型代码: 用非成员 begin/cend

写库代码时, 你面对的可能是 `std::vector`, 也可能是**原生数组**(没有成员函数)。这时应该用非成员版本:

```cpp
template<typename C>
void findAndInsert(C& container, int target, int insertVal) {
    using std::cbegin;
    using std::cend;
    auto it = std::find(cbegin(container), cend(container), target);
    container.insert(it, insertVal);
}
```

`using std::cbegin;` 的作用是让 `cbegin(container)` 通过普通非限定查找引入 std 候选，同时允许 ADL 找到关联命名空间的自由函数；不会自动把成员 cbegin 加进候选集。std::cbegin 自身基于 const 视图上的 begin

### 原生数组也能用

```cpp
int arr[] { 1, 2, 3 };
auto it = std::find(std::cbegin(arr), std::cend(arr), 2);
```

对 const 数组使用非成员 `begin`, 得到的就是指向 const 的指针 —— 在数组语境下, 它**就是** `const_iterator`

### C++11 的一个疏漏

C++11 只加了非成员 `begin` / `end`, 却**没加** `cbegin` / `cend` / `rbegin` / `rend`。C++14 才补齐。若你必须在 C++11 下写泛型代码, 可以自己实现:

```cpp
template<class C>
auto cbegin(const C& container) -> decltype(std::begin(container)) {
    return std::begin(container);      // 对 const 容器调 begin, 自然得到 const_iterator
}
```

技巧在于参数是 `const C&` —— 于是 `std::begin` 返回的就是 const 迭代器。这样即使是只提供 `begin` 而不提供 `cbegin` 的类型也能用

## 三、真实案例 - STL 中的 const 迭代器支持

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/xutility`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/xutility));`_NODISCARD` 等为库内部宏, 阅读时可忽略

### 非成员 begin 如何同时服务容器与数组

标准库的非成员 `begin` 有两个重载 —— 一个给容器, 一个给数组:

```cpp
// MSVC STL · stl/inc/xutility (有删节)
template <class _Container>
_NODISCARD constexpr auto begin(_Container& _Cont) noexcept(noexcept(_Cont.begin())) -> decltype(_Cont.begin()) {
    return _Cont.begin();
}
```

关键在**返回值推导** `-> decltype(_Cont.begin())`: 它不写死类型, 而是「容器给什么就返回什么」。于是当容器是 `const` 时, `_Cont.begin()` 返回 `const_iterator`, 这个非成员 `begin` 也就返回 `const_iterator` —— 不需要任何特殊处理

这正是上面「用 `const C&` 参数实现 cbegin」技巧的原理来源: **让 const 性通过参数传递下去, 而不是靠另写一个函数**

> 小结: `const_iterator` 的价值是「把只读意图写进类型」。C++11 补上了 `cbegin`/`cend` 和 `insert` 的支持, 让这条原本正确的原则第一次变得实用

## 四、注意事项

### auto 会拿到 iterator 还是 const_iterator?

取决于你调的是 `begin()` 还是 `cbegin()`:

```cpp
auto a = values.begin();    // iterator
auto b = values.cbegin();   // const_iterator
```

`auto` 不会「猜你想只读」。想要 const_iterator 必须显式写 `cbegin()`

### 范围 for 默认拿到的是非 const 引用

```cpp
for (auto& x : values) { }        // 可修改
for (const auto& x : values) { }  // 只读
```

范围 for 内部调的是 `begin()` / `end()`, 所以想在遍历时保证只读, 要自己写 `const auto&`

### const 容器自动给 const_iterator

```cpp
const std::vector<int> cv { 1, 2, 3 };
auto it = cv.begin();      // 已经是 const_iterator
```

`const` 容器的 `begin()` 返回 `const_iterator`。所以「把局部变量声明为 const」也能达到同样效果

### C++11 与 C++14 的差异

非成员 `cbegin` / `cend` 是 **C++14** 才有的。若目标标准是 C++11, 要么自己实现, 要么直接用成员 `cbegin()`

### 不要为此牺牲可读性

如果一个函数确实要修改元素, 那就该用 `iterator`。`const_iterator` 的使用条件是「这段逻辑不修改元素」, 不是为了统一而统一

## 五、练习代码

### 练习代码主题

- 0 - [const_iterator — cbegin 取用 / insert 接受 / 非成员版本](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/29-const-iterator/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker const-iterator
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++98(const_iterator); C++11 让它真正可用
> **后续优化**:
> - **C++11**:新增成员 `cbegin` / `cend`; `insert` / `erase` 接受 `const_iterator`
> - **C++14**:补齐非成员 `cbegin` / `cend` / `rbegin` / `rend`
> - **C++17**:`std::as_const` 与结构化支持, 让「临时转 const」更简洁
> - **C++20**:`std::ranges` 的 const 重载更系统化
>
> **教学提示**:本课练习以 c++23 编译, 非成员 `cbegin`/`cend` 可用; 若在 C++11 下, 需要自己补这两个模板

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
