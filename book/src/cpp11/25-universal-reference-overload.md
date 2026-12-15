<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./25-universal-reference-overload.html
[English]: ../en/cpp11/25-universal-reference-overload.html

# 通用引用的重载陷阱 - universal reference overload

`T&&` 是通用引用时, 它对**几乎任何实参都是精确匹配**. 于是当同一个函数名下既有通用引用模板又有普通重载时, 模板会抢走本该给别人的调用 —— 这是现代 C++ 里最隐蔽的一类 bug

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/overload_resolution) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/25-universal-reference-overload.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/25-universal-reference-overload/0.cpp) |  |

**为什么这是个陷阱?**

- 通用引用版本的匹配代价是「零转换」, 而非模板重载往往需要一次转换
- 重载决议只比「哪个匹配更好」, 不看作者意图
- 症状常常不是编译错误, 而是**悄悄走了错误的路径**: 该拷贝的变成移动、该进专用逻辑的进了通用逻辑

**为什么构造函数里最危险?**

- 拷贝构造/移动构造是编译器自动生成的, 作者往往忘了它们也参与重载
- 一个 `template<typename T> Person(T&&)` 会把 `Person&` 也精确匹配走, 从而**抢走拷贝构造**
- 派生类的拷贝/移动也会被基类的这个模板抢走

## 一、陷阱的机制

### 精确匹配优先于需要转换的匹配

```cpp
int via_string = 0, via_int = 0, via_tmpl = 0;

template<typename T> void log_it(T&& v)   { ++via_tmpl; }
void log_it(const std::string& s)         { ++via_string; }
void log_it(int i)                        { ++via_int; }

std::string msg = "a";
log_it(msg);        // 走 T&& —— 即使有 const string& 重载!
```

为什么? 因为左值 `std::string` 绑到 `T&&`(推成 `string&`)是**精确匹配**; 而绑到 `const std::string&` 需要一次**限定转换**(给对象加 `const`)。精确匹配胜出

### 整型: 字面量能走对, short 会走错

```cpp
log_it(42);                     // 走 int 版本 —— 实参本来就是 int, 精确匹配
log_it(static_cast<short>(7));  // 走 T&& —— short → int 需要整型提升!
```

`short` 到 `int` 是一次整型提升(转换), 而 `short` 到 `T&&` 是精确匹配。于是 `short` 被模板抢走。这与「短整型应该按 int 处理」的直觉正好相反

### 任何需要用户定义转换的类型都会被抢走

```cpp
struct Wrapper {
    operator int() const { return 1; }
};

log_it(Wrapper{});   // 走 T&& —— 转 int 需要用户定义转换
```

## 二、四种替代方案

### 方案一: 换个函数名

最直接 —— 如果有两个重载, 就让它们名字不同:

```cpp
void log_by_name(const std::string& s);
void log_by_index(int idx);
```

缺点: 构造函数做不到(名字固定为类名), 而且放弃重载本身也是一种表达力损失

### 方案二: 退回 const T&

放弃完美转发, 用 C++98 的 `const T&`:

```cpp
void log_it(const std::string& s);   // 拷贝一次, 但行为可预测
```

代价是效率: 右值也会被拷贝。但**行为正确**往往比省一次拷贝更重要

### 方案三: 按值传递

```cpp
void log_it(std::string s);   // 实参自动转换, 无歧义
```

配合 `std::move` 在内部转移, 对「一定会拷贝」的参数反而更高效(见「其他」中的按值传参建议)

### 方案四: 用 enable_if 约束模板

这是**保留完美转发**又避免误匹配的办法:

```cpp
template<typename T,
         std::enable_if_t<!std::is_integral_v<std::decay_t<T>>, int> = 0>
void handle(T&& v);      // 只服务非整型

void handle(int i);      // 整型走这里
```

两个细节:

- 条件是「非整型」, 于是整型被排除在模板之外
- 必须用 `std::decay_t<T>` 先剥掉引用与 cv —— 因为左值实参会让 `T` 推成 `int&`, 直接 `is_integral_v<int&>` 是 `false`

### 方案五: 标签分发(tag dispatch)

需要完美转发**又**要按类型分派时, 用一个额外参数当「标签」:

```cpp
template<typename T>
void logAndAdd(T&& name) {
    logAndAddImpl(std::forward<T>(name),
                  std::is_integral<std::remove_reference_t<T>>());
}

template<typename T>
void logAndAddImpl(T&& name, std::false_type) {   // 非整型
    names.emplace(std::forward<T>(name));
}

void logAndAddImpl(int idx, std::true_type) {     // 整型
    logAndAdd(nameFromIdx(idx));
}
```

关键在于把「选择哪个重载」这件事从**实参类型**转移到**显式的 tag 参数**上, 于是通用引用不再直接参与那个决策. 注意仍然要用 `remove_reference_t`, 理由同上一条

## 三、真实案例 - STL 中的约束范式

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/type_traits`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits));`_EXPORT_STD` / `_CONSTEXPR20` 等为库内部宏

### std::swap 的重载约束

标准库的 `swap` 有一组重载, 若不加约束, 某个通用版本会把数组版本、以及对「不可移动类型」的调用都吞掉。所以它用 `enable_if` 精确限定每个重载的适用范围:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
_EXPORT_STD template <class _Ty, enable_if_t<is_move_constructible_v<_Ty> && is_move_assignable_v<_Ty>, int> = 0>
_CONSTEXPR20 void swap(_Ty&, _Ty&) noexcept(is_nothrow_move_constructible_v<_Ty> && is_nothrow_move_assignable_v<_Ty>);

_EXPORT_STD template <class _Ty, size_t _Size, enable_if_t<_Is_swappable<_Ty>::value, int> = 0>
_CONSTEXPR20 void swap(_Ty (&)[_Size], _Ty (&)[_Size]) noexcept(_Is_nothrow_swappable<_Ty>::value);
```

第一个只能用于「可移动构造且可移动赋值」的类型; 第二个专门服务数组。两条约束互不重叠, 于是每次调用恰好一个候选存活

这里还藏着 C++17 之前的一层保护:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
#if _HAS_CXX17
_EXPORT_STD template <class _Ty, enable_if_t<is_move_constructible_v<_Ty> && is_move_assignable_v<_Ty>, int> = 0>
#else // ^^^ _HAS_CXX17 / !_HAS_CXX17 vvv
template <class _Ty, int _Enabled = 0>
#endif // ^^^ !_HAS_CXX17 ^^^
_CONSTEXPR20 void swap(_Ty&, _Ty&) noexcept(...);
```

标准库为 C++17 前后的不同重载环境准备了两套签名 —— 说明「用约束精确控制候选集」这件事在库设计里是刚需, 而不是可选技巧

> 小结: 通用引用本身没问题, 问题在于它和重载共存. 标准库的做法是**始终给通用引用加约束**, 让它只覆盖它该覆盖的类型。C++20 之后, `requires` 子句把这层约束写得更清楚

## 四、注意事项

### 构造函数是最危险的场景

```cpp
class Person {
public:
    template<typename T>
    explicit Person(T&& n);   // 会抢走拷贝构造!
};
```

当你写 `Person p2(p1);` 时, `p1` 是左值 `Person`, `T` 推成 `Person&`, 模板实例化出的签名 `Person(Person&)` 比编译器生成的 `Person(const Person&)` **更匹配**, 于是拷贝走的是模板 —— 通常直接在模板体内部报错

同样地, 派生类拷贝时把派生对象传给基类构造函数, 也是精确实参 → 模板胜出 → 基类部分被错误转发

### 约束里必须用 decay / remove_reference

```cpp
template<typename T, std::enable_if_t<!std::is_integral_v<T>, int> = 0>
void f(T&&);      // 错: 左值传进来 T = int&, is_integral_v<int&> 是 false
```

正确写法:

```cpp
template<typename T, std::enable_if_t<!std::is_integral_v<std::remove_reference_t<T>>, int> = 0>
void f(T&&);
```

### 继承关系也要排除

若要约束「不是 Person 也不是 Person 派生类」, 单用 `is_same` 不够, 要用 `is_base_of`:

```cpp
!std::is_base_of_v<Person, std::decay_t<T>>
```

`is_base_of<T, T>` 为真, 因此这条同时排除了 Person 自己与所有派生类

### 完美转发的代价: 错误信息会爆炸

用通用引用+约束的方案最有效率, 但一旦调用方传了不合法参数, 错误信息会从「深层实现」冒出来, 动辄上百行。可以在函数体开头加 `static_assert` 提前给出清晰消息:

```cpp
static_assert(std::is_constructible_v<std::string, T>,
              "参数无法构造 std::string");
```

### 选哪个方案?

| 场景 | 推荐 |
| --- | --- |
| 能改名 | 换函数名, 最简单 |
| 不需要完美转发 | `const T&` 或按值 |
| 需要完美转发且要分派 | tag dispatch |
| 需要完美转发且要限制范围 | `enable_if` 约束 |

## 五、练习代码

### 练习代码主题

- 0 - [重载陷阱 — 通用引用抢走 const T& / short / 自定义转换类型](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/25-universal-reference-overload/0.cpp)
- 1 - [用 enable_if 约束 — 把整型从模板的候选集里排除](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/25-universal-reference-overload/1.cpp)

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
d2x checker universal-reference-overload
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:通用引用与 `std::forward` 为 C++11; `std::enable_if` 为 C++11
> **后续优化**:
> - **C++14**:`enable_if_t` / `decay_t` 别名模板让约束写法大幅简化
> - **C++17**:`if constexpr` 可在函数体内替代部分 tag dispatch, 见 [if constexpr](../cpp17/01-if-constexpr.md)
> - **C++20**:`requires` 子句替代绝大多数 `enable_if`, 错误信息与可读性同时改善
>
> **教学提示**:本课练习用 C++11 手法(`enable_if`)实现 —— 因为要讲清机制; 现代代码优先用 C++20 约束

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
