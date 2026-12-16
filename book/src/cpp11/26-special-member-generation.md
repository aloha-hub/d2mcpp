<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./26-special-member-generation.html
[English]: ../en/cpp11/26-special-member-generation.html

# 特殊成员函数的生成规则 - special member generation

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

C++11 给「特殊成员函数」的自动生成规则改了一大圈: 新增了移动构造与移动赋值, 同时让析构、拷贝、移动三者互相**抑制**. 这些规则平时看不见, 但一旦踩到, 症状往往是「性能莫名其妙掉了几个数量级」而不是编译错误

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/move_constructor) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/26-special-member-generation.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/26-special-member-generation/0.cpp) |  |

**为什么必须搞清楚?**

- 「移动」只有在移动操作**真的存在**时才会发生; 否则 `std::move` 会静默退化成拷贝
- 声明一个析构或拷贝, 就可能悄悄让类型失去移动能力
- 而 `std::is_move_constructible` 对此**仍然返回 true**, 所以它无法用来判断

**六个特殊成员**

| 成员 | 何时自动生成 |
| --- | --- |
| 默认构造 | 类没有用户声明的**任何**构造函数 |
| 析构 | 没有用户声明时隐式声明；异常规格还取决于成员/基类 |
| 拷贝构造 | 无用户声明拷贝构造时隐式声明；声明移动会使隐式版本被删除 |
| 拷贝赋值 | 无用户声明拷贝赋值时隐式声明；声明移动会使隐式版本被删除 |
| 移动构造 | 没有用户声明的**拷贝操作、移动操作、析构** |
| 移动赋值 | 同上 |

## 一、三条互相抑制的规则

### 规则一: 声明移动操作 → 拷贝操作被 delete

<!-- cpp-check: std=c++17 headers=string,type_traits -->
```cpp
struct MoveOnly {
    std::string s;
    MoveOnly() = default;
    MoveOnly(MoveOnly&&) = default;    // 只声明了移动构造
};

static_assert(!std::is_copy_constructible_v<MoveOnly>);   // false —— 拷贝构造被隐式删除
```

注意是 **delete** 而不是「不生成」: 一旦你显式调用拷贝, 会得到明确的编译错误, 而不是找不到函数的怪异报错

### 规则二: 声明析构 → 移动操作不生成

<!-- cpp-check: std=c++11 headers=string,type_traits -->
```cpp
struct WithDtor {
    std::string s;
    ~WithDtor() {}      // 只加了一个析构
};
```
<!-- cpp-check-after:
static_assert(std::is_move_constructible<WithDtor>::value, "copy may accept a right value");
-->

此时 `WithDtor` 的移动构造**不再生成**。但关键在于: 它**没有**被 delete, 而是不存在 —— 于是 `std::move` 会退回到拷贝

### 规则三: 后果 —— is_move_constructible 会骗你

这就是本课最重要的陷阱:

```cpp
std::is_move_constructible_v<WithDtor>;   // 仍然是 true!
```

因为「能用 `T&&` 构造」这件事在拷贝构造存在时也成立(拷贝构造能接受右值)。所以这个 trait 判断的是「能不能从右值构造」, 不是「有没有移动构造」

**如何确认实际调用了哪种操作？** 使用构造/赋值日志或计数器，并审查特殊成员的声明。源对象保持原值不能证明未发生移动；默认移动标量成员就可能保留原值。string 移动后 empty() 也不保证为 true。is_move_constructible 判断的是能否从 T&& 构造，并不承诺存在某个特定签名的移动构造函数。

### 综合: 一个真实的性能事故

```cpp
class StringTable {
public:
    StringTable() {}
    ~StringTable()                          // 为了打日志加了个析构
    { makeLogEntry("destroyed"); }

private:
    std::map<int, std::string> values;      // 内部是一棵红黑树
};
```

看起来只是加了一行日志。但析构的存在**抑制了移动操作**, 所以这个类的「移动」全部退化成拷贝 —— 拷贝整棵 `std::map` 比移动慢几个数量级。功能测试会全过, 性能却崩了

## 二、修复: 显式 =default

### 补齐四个特殊成员

```cpp
class TableFixed {
public:
    TableFixed() = default;
    TableFixed(TableFixed&&) = default;                  // 移动构造
    TableFixed& operator=(TableFixed&&) = default;       // 移动赋值
    TableFixed(const TableFixed&) = default;             // 拷贝构造
    TableFixed& operator=(const TableFixed&) = default;  // 拷贝赋值
    ~TableFixed() { /* 日志 */ }
};
```

顺序上要留意: 声明移动会抑制拷贝, 所以要**显式把拷贝也写出来**

### 多态基类的标准写法

多态基类几乎一定有虚析构, 于是隐式移动被抑制，但拷贝仍可能接受右值。若需要可移动(比如在容器里搬来搬去), 标准写法是:

```cpp
class Base {
public:
    virtual ~Base() = default;
    Base(Base&&) = default;
    Base& operator=(Base&&) = default;
    Base(const Base&) = default;
    Base& operator=(const Base&) = default;
};
```

### 即使编译器会自动生成, 也值得显式写出来

```cpp
class StringTable {
public:
    StringTable() = default;
    StringTable(const StringTable&) = default;
    StringTable& operator=(const StringTable&) = default;
    StringTable(StringTable&&) = default;                 // 显式声明
    StringTable& operator=(StringTable&&) = default;      // 显式声明
};
```

好处是: 将来有人加了个析构, **不会**悄悄把移动抑制掉。`= default` 在这里起的是「声明意图 + 锁定行为」的作用

## 三、真实案例 - STL 中的特殊成员约定

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector));`_CONSTEXPR20` / `_STD` 等为库内部宏

### vector 的移动赋值: 声明得清清楚楚

`std::vector` 同时需要拷贝和移动, 所以它必须把两者都显式声明 —— 否则声明了析构(它确实有)就会抑制移动:

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 vector& operator=(vector&& _Right)
    noexcept(_Choose_pocma_v<_Alty> != _Pocma_values::_No_propagate_allocators) {
```

注意 `noexcept` 的条件: 这里检查的是分配器传播/相等性相关策略，不是元素的移动赋值属性。默认 allocator 下，vector 可直接转移存储，即使元素移动赋值可能抛出也可具有 noexcept 保证。这让容器把自身的异常规格**精确传播**给使用者

### swap: 同时需要移动构造与移动赋值

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
_EXPORT_STD template <class _Ty, enable_if_t<is_move_constructible_v<_Ty> && is_move_assignable_v<_Ty>, int> = 0>
_CONSTEXPR20 void swap(_Ty&, _Ty&) noexcept(is_nothrow_move_constructible_v<_Ty> && is_nothrow_move_assignable_v<_Ty>);
```

`swap` 的标准实现就是「移动构造一个临时 + 两次移动赋值」。因此需要能完成相应的构造和赋值表达式；这些 traits 可能因拷贝可接受右值而为真，不能据此判断一定存在移动特殊成员

> 小结: 标准库对特殊成员的显式声明几乎是「一个不漏」的。这不是啰嗦, 而是为了让「移动能力」稳定存在 —— 一旦某个类依赖自动生成, 后续任何改动(哪怕只是加个析构)都可能悄悄破坏它

## 四、注意事项

### 析构默认是 noexcept

析构函数未显式指定的异常规格会结合成员/基类析构决定，通常为 noexcept，但不是无条件如此。若你的析构可能抛异常(强烈不建议), 要显式写 `noexcept(false)`, 且要清楚: 栈展开过程中抛出的第二个异常会直接 `terminate`

### 移动操作不是「一定发生」

即使移动构造存在, 编译器也可能选择拷贝(例如源对象是 `const`, 或类型没有 nothrow 移动)。写了移动不等于每次都会移动

### 成员的类型也会限制移动

```cpp
struct Holder {
    std::mutex m;      // mutex 不可移动
    std::string s;
};
```

`Holder` 的移动构造会被**自动删除**(因为成员不可移动)。这种类型的对象只能通过指针/引用传递

### 成员函数模板不阻止生成

```cpp
class Widget {
    template<typename T> Widget(const T& rhs);   // 是模板, 不是拷贝构造
};
```

这条模板**不会**阻止编译器生成真正的拷贝构造 —— 两者可以共存, 且调用时可能产生歧义。这是编译错误信息的经典来源

### C++20 的变化

C++20 引入默认比较规则，但用户声明 operator== 不会像析构函数那样抑制隐式移动。聚合判定对构造函数反而收紧：禁止 user-declared 构造，首次声明为 = default 也计入。

## 五、练习代码

### 练习代码主题

- 0 - [生成规则 — delete / 抑制 / 移动退化成拷贝](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/26-special-member-generation/0.cpp)
- 1 - [用 =default 修复 — 需要析构又要可移动](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/26-special-member-generation/1.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker special-member-generation
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:移动构造/移动赋值为 C++11; 规则表在 C++11 后基本稳定
> **后续优化**:
> - **C++11**:`= default` / `= delete` 让「显式声明意图」成为可能, 见 [default 和 delete](./01-default-and-delete.md)
> - **C++17**:保证复制省略, 让部分「本该移动」的场景根本不需要移动
> - **C++20**:比较运算符的生成规则加入这套体系
>
> **教学提示**:本课前置章节是 [default 和 delete](./01-default-and-delete.md) 与 [移动语义](./05-move-semantics.md)

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
