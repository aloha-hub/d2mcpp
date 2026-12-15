<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./07-nsdmi-aggregate.html
[English]: ../en/cpp17/07-nsdmi-aggregate.html

# 聚合类型与默认成员初始化 - aggregate with NSDMI

聚合类型(aggregate)原本指「没有用户声明构造函数、所有成员 public、没有基类的 struct/array」. C++11 引入默认成员初始化器(NSDMI)后, 聚合的定义一度变得很微妙; C++14 和 C++17 陆续放宽限制, 让「聚合 + 默认值」终于可以自然地一起用

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/aggregate_initialization) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/07-nsdmi-aggregate.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/07-nsdmi-aggregate/0.cpp) |  |

**为什么引入?**

- 纯数据结构的 struct 最自然的写法是「给每个成员一个合理的默认值」, 但这在 C++11 里会让它**不再是聚合**
- 大型配置结构体动辄十几个字段, 逐个在构造函数里赋值既啰嗦又容易漏
- 需要一种「既是聚合(可以列表初始化), 又有默认值」的写法

**C++11 / C++14 / C++17 的差别?**

- **C++11**: 有 NSDMI 的类**不是聚合** —— 于是 `Config c { 1920 };` 编译失败
- **C++14**: 放宽了 —— 有 NSDMI 仍然是聚合
- **C++17**: 进一步放宽基类限制, 带公开基类的类也可以是聚合

## 一、基础用法和场景

### 带默认值的聚合

```cpp
struct Config {
    int  width  = 800;
    int  height = 600;
    bool vsync  = true;
};

Config c1 {};              // 全部取默认值
Config c2 { 1920 };        // width = 1920, 其余取默认值
Config c3 { 1280, 1080 };  // width/height 覆盖, vsync 取默认
```

这是本课的核心用法: 省略的成员自动取 NSDMI 的值。C++11 里这三行只有第一行能编译

### 初始化顺序与省略规则

聚合初始化**按成员声明顺序**对应, 且只能**从后往前**省略:

```cpp
Config ok   { 1920, 1080 };        // ok
// Config bad { 1920, , true };     // error: 不能跳过中间成员
```

想只设置第 2 个成员, 必须把第 1 个也写出来 —— C++20 的指定初始化器(designated initializers)才解决了这个问题

### C++17: 带基类的聚合

```cpp
struct Extra {
    int id = 1;
};

struct Derived : Extra {
    int value = 10;
};

Derived d { {}, 42 };      // 基类初始化器写 {} 表示取默认
```

C++17 之前, 有基类的类不是聚合, `Derived d { {}, 42 };` 无法编译。C++17 放宽后, 只要基类是 public 且非虚, 就可以这样写

### 聚合与 std::array

`std::array` 是聚合, 也支持「省略尾部元素, 剩余取默认值」:

```cpp
std::array<int, 4> a { 1, 2 };   // a == {1, 2, 0, 0}
```

这里的 `0` 来自值初始化, 而不是 NSDMI —— `std::array` 的元素没有默认成员初始化器

### 何时一个类不再是聚合

以下任一条件都会让它失去聚合资格:

- 有用户声明的构造函数(包括 `= default` 之外的任何形式)
- 有 private / protected 的非静态数据成员
- 有虚函数或虚基类
- 有 private / protected / 虚基类(C++17 起)

```cpp
struct NotAggregate {
    int x = 0;
    NotAggregate() {}        // 有构造函数 → 不再是聚合
};
```

## 二、真实案例 - STL 中的聚合与 NSDMI

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/vector));`_CONSTEXPR20` 等为库内部宏, 阅读时可忽略

### vector 位图特化里的局部状态

MSVC STL 的 `vector<bool>` 内部有一个记录「是否已拷贝」的小标志, 用的是 NSDMI:

```cpp
// MSVC STL · stl/inc/vector (有删节)
const auto _Oldsize = static_cast<size_type>(_Mylast - _Myfirst);
if (_Newsize > _Oldsize) {
    bool _Copied = false;
    if constexpr (_Iter_copy_cat<_Iter, pointer>::_Bitcopy_assignable) {
        // ...
    }
}
```

这里 `bool _Copied = false;` 就是一个带默认值的局部状态。同样的写法在类成员上就是 NSDMI —— 标准库大量使用它来保证「未显式赋值的成员也有确定初值」, 避免未初始化读取

> 小结: NSDMI 的价值在于把「默认值」写在**成员声明处**, 而不是散落在各个构造函数里. 聚合资格放宽之后, 「纯数据结构 + 合理默认值 + 列表初始化」这三件事终于可以同时成立

## 三、注意事项

### C++14 之前不是聚合

这是最容易踩版本坑的地方。`struct { int x = 0; };` 在 C++11 里**不是聚合**, 所以 `S s { 1 };` 是编译错误。如果你的代码要支持 C++11, 就得改用构造函数, 或者去掉 NSDMI

### 省略只能从尾部开始

```cpp
struct P { int x = 1; int y = 2; int z = 3; };

P a { 9 };          // ok: x=9, y=2, z=3
// P b { , 9 };      // error: 不能跳过 x
```

想指定中间成员, C++20 的指定初始化器才是正解:

```cpp
// C++20
P c { .y = 9 };     // x=1, y=9, z=3
```

### 聚合初始化不做窄化

```cpp
struct S { int x; };

// S s { 3.14 };    // error: 花括号初始化禁止窄化
S s = { 3.14 };     // ok(会警告): 拷贝初始化允许
```

聚合初始化走的是列表初始化规则, 因此继承了「禁止窄化转换」这条约束 —— 这是好事, 能挡掉一类精度丢失

### 基类初始化器必须写在前面

C++17 的多基类聚合里, 基类初始化器的顺序严格按**基类声明顺序**排在成员之前:

```cpp
struct A { int a = 1; };
struct B { int b = 2; };
struct C : A, B { int c = 3; };

C x { {}, {}, 9 };    // a=1, b=2, c=9
```

### 不要在有不变式的地方用聚合

聚合意味着「任何人都能直接改任何成员」. 如果类型需要维持某种不变式(比如「size 必须等于 data 的长度」), 那它就不该是聚合, 应该用构造函数 + private 成员

## 四、练习代码

### 练习代码主题

- 0 - [聚合 + NSDMI — 默认值 / 部分覆盖 / 带基类的聚合](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/07-nsdmi-aggregate/0.cpp)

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
d2x checker nsdmi-aggregate
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **C++11**:引入 NSDMI, 但有 NSDMI 的类**不是聚合**
> **C++14**:放宽 —— 有 NSDMI 仍是聚合
> **C++17**:进一步放宽 —— 带公开非虚基类的类也可以是聚合(本课练习覆盖)
> **C++20**:支持指定初始化器 `{ .y = 9 }`, 可以跳过中间成员
>
> **教学提示**:本课按 C++17 的规则编写; C++20 的指定初始化器是另一个独立特性

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
