<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./42-auto-proxy-types.html
[English]: ../en/cpp11/42-auto-proxy-types.html

# 代理类与显式类型初始化 - auto deducing proxy types

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`auto` 几乎总是对的, 但有一类情况它会推导出**你根本没见过的类型** —— 代理类(proxy class). 而有些代理类的设计寿命只有**一条语句**, 一旦被 `auto` 保存下来, 就立刻变成悬垂引用

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/vector_bool/reference) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/42-auto-proxy-types.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/42-auto-proxy-types/0.cpp) |  |

**什么代理类**

代理类用来**模仿并增强**某个类型的行为, 但自身是另一个类型。两种常见分类:

| 类型 | 是否对使用者可见 |
| --- | --- |
| `std::shared_ptr` / `std::unique_ptr` | **可见** —— 你明确知道自己在用智能指针 |
| `std::vector<bool>::reference` / `std::bitset::reference` | **不可见** —— 设计上就是要你忽略它 |

**问题就出在第二类**: 它们「假装」自己是引用, 而 `auto` 会把伪装揭穿

## 一、`std::vector<bool>` 的代理类

### 为什么需要代理

`std::vector<bool>` 对 bool 做了**位压缩**(每个元素只占 1 bit), 因此无法返回 `bool&`(没有哪个 bit 能有独立地址)。于是 `operator[]` 返回一个代理对象:

<!-- cpp-check: std=c++11 headers=vector,type_traits scope=main mode=run -->
```cpp
std::vector<bool> vb { false, true };

auto proxy = vb[1];       // 类型是 vector<bool>::reference, 不是 bool!
bool real  = vb[1];       // 类型是 bool
```
<!-- cpp-check-after:
static_assert(!std::is_same<decltype(proxy), bool>::value, "proxy retained");
static_assert(std::is_same<decltype(real), bool>::value, "value converted");
proxy = false;
return vb[1] || !real;
-->

标准库的声明写得很清楚:

```cpp
namespace std {
    template<class Allocator>
    class vector<bool, Allocator> {
    public:
        class reference { /* ... */ };
        reference operator[](size_type n);     // 返回 reference, 不是 bool&
    };
}
```

### 类型验证

```cpp
std::is_same_v<decltype(proxy), bool>   // false
std::is_same_v<decltype(real),  bool>   // true
```

实测还能看到大小差异: 代理类通常 16 字节(一个指针 + 偏移), 而 `bool` 是 1 字节

## 二、悬垂的经典场景

### 问题代码

```cpp
std::vector<bool> features(const Widget& w);

// 看起来无害
auto highPriority = features(w)[5];
processWidget(w, highPriority);      // 未定义行为!
```

### 发生了什么

`features(w)` 返回一个**临时** `std::vector<bool>`(记为 `temp`):

1. `temp[5]` 返回代理对象, 内部持有**指向 `temp` 内部 word 的指针** + bit 偏移
2. `auto` 把这份代理**拷贝**给 `highPriority`
3. 语句结束, `temp` 被销毁
4. `highPriority` 里的指针**悬垂**

之后用 `highPriority` 就是未定义行为

### 为什么显式 bool 就没问题

```cpp
bool highPriority = features(w)[5];
```

区别在于: 代理会被**隐式转换**成 `bool`, 转换过程会解引用指针、取出那个 bit 的值。于是 `highPriority` 保存的是**值的副本**, 与 `temp` 的生命周期无关

**这就是整件事的核心**: `bool` 存值, 代理存指针

## 三、解法: 显式类型初始化惯用法

```cpp
auto highPriority = static_cast<bool>(features(w)[5]);
```

「用 `auto` 声明, 但强制转换表达式的类型」—— 这个模式叫**显式类型初始化惯用法**(the explicitly typed initializer idiom)

它的作用:

- `auto` 仍然工作(不违反「用 auto」的建议)
- 但推导起点被 `static_cast` 固定为目标类型
- 于是不会有「推导出代理类」的意外

C++11 时代也可以用等价的写法:

```cpp
auto highPriority = bool(features(w)[5]);
```

## 四、这个惯用法的第二重价值: 表达意图

它不只用来防代理类, 也用来**明确表达类型转换是有意的**:

```cpp
double calcEpsilon();

float ep = calcEpsilon();                     // 看不出是否有意降精度
auto ep = static_cast<float>(calcEpsilon());  // 明确: 我确实要 float
```

```cpp
// 有意的截断
double ratio = 0.5;
auto index = static_cast<int>(ratio * c.size());   // 明确表达「我要 int」
```

对比 `int index = ratio * c.size();` —— 读者无法判断这是有意截断还是疏忽

## 五、真实案例 - STL 中的代理类声明

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector));`_EXPORT_STD` / `_STD` 等为库内部宏, 阅读时可忽略

### `vector<bool>` 的特化里嵌套定义了 reference

标准库的 `vector<bool>` 是一个**特化版本**, 它的 `reference` 是一个嵌套类:

```cpp
// MSVC STL · stl/inc/vector (有删节)
_EXPORT_STD class vector<bool, _Alloc> : public _Vb_val<_Alloc> {
```

这个特化与普通的 `vector<T>` **是完全不同的实现** —— 普通版本的数据在堆上连续存放, 而 `bool` 特化按位压缩。所以 `operator[]` 的返回类型也必然不同

### 为什么标准不「修好」它

`vector<bool>` 的位压缩是 C++98 就定下的设计, 现在已被广泛认为是个历史错误(很多风格指南建议避免使用 `vector<bool>`)。但因为 ABI 兼容性, 标准无法修改 —— 只能靠使用者在 `auto` 场景下自己小心

> 小结: 不可见的代理类不适合 `auto`. 判断标准很简单: **如果你不知道 `operator[]` 返回什么, 就不要用 `auto` 直接接住它** —— 或者用 `static_cast` 显式指定你想要的类型

## 六、注意事项

### 怎么发现代理类

没有文档时, 看函数签名:

```cpp
reference operator[](size_type n);     // 返回 reference 而非 bool& → 有代理
```

记住「正常应该是 `T&`」, 一旦返回类型不是引用, 就值得警惕

### 表达式模板也是代理

数值计算库常用表达式模板提升效率:

```cpp
auto sum = m1 + m2 + m3 + m4;         // 可能是 Sum<Sum<Matrix,Matrix>,...> 代理
auto sum = static_cast<Matrix>(m1 + m2 + m3 + m4);   // 明确要结果
```

代理类可能持有对操作数的引用, 一旦操作数是临时对象就有同样的悬垂风险

### 智能指针是可见代理, 可以放心用

`std::shared_ptr` / `std::unique_ptr` 虽然也是代理, 但它们的语义使用者完全清楚, 且不依赖语句级生命周期。**不需要**对它们用 `static_cast`

### 不用 auto 也能避开

```cpp
bool highPriority = features(w)[5];    // 直接写目标类型
```

这是最直白的写法。显式类型初始化惯用法的优势在于保留 `auto` 的其它好处(如不支持隐式类型变化), 但如果你觉得 `static_cast` 太啰嗦, 直接写类型也完全可以

### 别忘了 vector<bool> 本身的坑

除了代理类, `vector<bool>` 还有:

- 不能取元素地址
- 引用语义特殊
- 并发写不同元素也会冲突(因为共享同一个 word)

**很多项目直接禁用 `vector<bool>`**, 改用 `vector<char>` 或 `bitset`

## 七、练习代码

### 练习代码主题

- 0 - [代理类 — auto 推导出 reference / static_cast 修正 / 有意降精度](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/42-auto-proxy-types/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker auto-proxy-types
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:`auto` 为 C++11; 代理类与 `static_cast` 一直是既有手段
> **后续优化**:
> - **C++11**:`auto` 让代理类问题变得普遍(之前必须手写类型, 反而不会踩坑)
> - **N3922 缺陷修正**：auto x{1} 推导修正，现代实现通常追溯旧模式, 但代理类问题与此无关, 依然存在
> - **C++23**:`std::ranges` 的视图(view)也是代理, 同样不适合直接 `auto` 接住
>
> **教学提示**:本课与 [模板类型推导](./24-template-type-deduction.md) 互为补充 —— 那章讲推导规则, 这章讲规则推导出「不该要的类型」时怎么办

## 八、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
