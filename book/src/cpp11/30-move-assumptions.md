<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./30-move-assumptions.html
[English]: ../en/cpp11/30-move-assumptions.html

# 对移动操作的清醒认识 - move assumptions

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

移动语义是 C++11 最响亮的名片, 但「移动一定发生、移动一定更快、移动一定被用上」这三个假设都不成立. 本章把移动语义的三个方面风险说清楚

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/move) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/30-move-assumptions.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/30-move-assumptions/0.cpp) |  |

**三种「移动不靠谱」**

| 情况 | 含义 |
| --- | --- |
| **没有移动操作** | 类型没提供, 或移动被抑制 → `std::move` 静默退化成拷贝 |
| **移动不更快** | 移动操作存在, 但复杂度与拷贝相同(如 `std::array`) |
| **移动不被使用** | 上下文要求 `noexcept`, 而移动没标 `noexcept` → 容器退回拷贝 |

**还有一个**: 源对象必须是右值。左值不会触发移动(除非显式 `std::move`)

## 一、移动不总是存在

### 类型可能压根没有移动操作

<!-- cpp-check: std=c++11 headers=string,utility,type_traits scope=main -->
```cpp
struct NoMove {
    std::string s;
    ~NoMove() {}          // 声明析构 → 移动被抑制
};

NoMove a;
NoMove b = std::move(a);  // 实际调用的是拷贝构造
a.s;                      // 仍然完好
```
<!-- cpp-check-after:
static_assert(std::is_copy_constructible<NoMove>::value, "copy available");
static_assert(std::is_move_constructible<NoMove>::value, "trait does not prove a move member");
-->

应检查特殊成员声明，并用构造/赋值日志确认操作；源对象是否改变不能可靠区分拷贝和移动。is_move_constructible 只判断能否从右值构造。详见 [特殊成员函数的生成规则](./26-special-member-generation.md)

### 移动不总是廉价

这是最容易被忽略的一点。**容器的移动复杂度取决于它的存储方式**:

| 容器 | 移动复杂度 | 原因 |
| --- | --- | --- |
| `std::vector` | 常数 | 只搬内部指针 |
| `std::string` | 常数(但短字符串可能更慢) | 见下面 SSO |
| `std::array` | **线性** | 数据就在对象内部, 必须逐个移动元素 |

```cpp
std::array<Widget, 10000> aw1;
auto aw2 = std::move(aw1);   // 逐元素移动 10000 次!
```

「移动一个容器就像搬几个指针」这句话对 `std::array` **完全不成立**, 因为它根本没有堆缓冲区可搬

### std::string 的 SSO 反例

大多数实现有**短字符串优化(SSO)**: 长度较短(通常 15 字节以内)的字符串直接存在对象内部缓冲区里, 不分配堆。

```cpp
std::string short_s = "hi";     // 存在对象内部
std::string long_s(1000, 'x');  // 存在堆上

auto m1 = std::move(short_s);   // 得逐字节拷贝 → 不比拷贝快
auto m2 = std::move(long_s);    // 只搬指针 → 快
```

所以「移动 `std::string` 一定比拷贝快」也是错的 —— 短字符串时两者几乎相同

## 二、移动不总被使用

### noexcept 决定容器是否敢用移动

标准库容器提供**强异常安全保证**。设想 `vector` 扩容时逐元素搬移, 如果搬第 5 个时抛异常, 前 4 个已经移到新缓冲区, 旧缓冲区里的它们就成了空壳 —— 无法回滚。

vector 扩容通常在移动不抛或无法拷贝时使用移动；可拷贝但移动可能抛出时可选择拷贝以维持相应保证。若只可使用可抛出的移动，其异常保证需要单独检查。

```cpp
struct ThrowingMove {
    std::string s;
    ThrowingMove(ThrowingMove&& other) : s(std::move(other.s)) {}   // 缺 noexcept
};

std::is_nothrow_move_constructible_v<ThrowingMove>;   // false
```

**结论**：实际不抛时应准确标注 noexcept；实际可能抛时不能为追求性能而作假。是否退回拷贝及收益大小取决于类型和具体操作。

```cpp
struct GoodMove {
    std::string s;
    GoodMove(GoodMove&& other) noexcept : s(std::move(other.s)) {}
};
```

### 相关工具: move_if_noexcept

标准库内部用 `std::move_if_noexcept` 做这个判断: 移动不抛或类型不可拷贝时返回右值引用；否则返回 const 左值引用，以便使用拷贝

## 三、真实案例 - STL 中移动的适用边界

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector));`_CONSTEXPR20` 等为库内部宏, 阅读时可忽略

### vector 的存储转移与分配器

普通移动构造可转移堆存储，通常不逐元素移动。移动赋值还需考虑是否传播分配器、分配器是否相等；不相等且不传播的分配器可能要求逐元素处理。不能把所有 vector 移动一概称为“只搬三个指针”。

实际 MSVC STL 的异常规格可见 [vector 的移动赋值](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector#L800-L802)：

```cpp
_CONSTEXPR20 vector& operator=(vector&& _Right)
    noexcept(_Choose_pocma_v<_Alty> != _Pocma_values::_No_propagate_allocators) {
    // 函数体省略；该内部策略围绕分配器，不是 value_type
```

与之相比，array 的元素嵌在自身存储中，需要逐元素处理。复杂度、分配器条件和元素类型应分别分析。

> 小结: 移动语义的收益取决于**数据结构**, 而不是语言特性本身. 判断一段代码能不能从移动中获益, 要看三件事: 类型有没有移动操作、移动是不是真的更廉价、以及调用上下文需不需要 `noexcept`

## 四、注意事项

### 给移动操作加 noexcept

这是本章最实用的一条建议。移动操作几乎总是不该抛异常的(只是转移资源), 是否使用还取决于拷贝可用性和具体容器操作，不能为此将可抛出的实现错误标为 noexcept

### std::move 不移动任何东西

`std::move` 只是一个 `static_cast<T&&>`。如果没有移动构造函数, 它转出来的右值仍然会去匹配拷贝构造

### 别对 const 对象 move

```cpp
const std::string cs = "hello";
auto x = std::move(cs);   // 变成 const string&&, 无法匹配 string&& → 拷贝
```

`std::move` 作用在 const 对象上得到的是 `const T&&`, 而移动构造接受的是 `T&&`, 匹配不上, 于是静默拷贝

### 模板代码里要保守

不知道 `T` 是什么时, 不能假设移动存在或廉价。这也是为什么标准库的泛型实现总是配合 `is_nothrow_move_constructible` 之类的 trait 做判断

### 什么时候可以放心用

你**确知**具体类型(不是模板参数), 并且查过它的移动操作是 `noexcept` 且廉价 —— 这时可以放心用移动替换拷贝。本章的保守假设只针对「不确定」的场景

## 五、练习代码

### 练习代码主题

- 0 - [移动的三个不 — array 的线性移动 / vector 的常数移动 / 抑制与 noexcept](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/30-move-assumptions/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker move-assumptions
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:移动语义为 C++11
> **后续优化**:
> - **C++17**:保证复制省略, 部分「本该移动」的场景根本不需要移动
> - **C++20**:`requires` 可以更清楚地表达「需要 nothrow 移动」这类约束
>
> **教学提示**:本课前置章节是 [移动语义](./05-move-semantics.md) 与 [特殊成员函数的生成规则](./26-special-member-generation.md)

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
