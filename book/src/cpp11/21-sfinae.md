<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./21-sfinae.html
[English]: ../en/cpp11/21-sfinae.html

# SFINAE - 替换失败不是错误

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

SFINAE 是 **S**ubstitution **F**ailure **I**s **N**ot **A**n **E**rror 的缩写: 当模板参数替换导致某个表达式非法时, 编译器**不会报错**, 只是把这个候选从重载决议里剔除. 这是 C++11 时代实现「按条件启用/禁用某个模板」的核心机制

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/sfinae) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/21-sfinae.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/21-sfinae/0.cpp) |  |

**为什么引入?**

- 模板重载时, 经常需要「只有当 T 满足某个条件时才启用这个版本」
- 语言没有直接的「条件编译模板」语法, 只能靠「让不满足条件的版本**被丢弃**」
- 需要有明确的规则说明「什么情况下算作可丢弃的失败」而不是硬错误

**和 static_assert / if constexpr 的区别?**

- `static_assert` —— 条件不满足时**直接报错**, 不参与重载决议
- `if constexpr`(C++17) —— 在函数**体内**分派, 但候选已经被选中了
- SFINAE —— 在**重载决议阶段**就剔除候选, 影响「哪个函数被调用」

## 一、基础用法和场景

### enable_if 的原理

`std::enable_if` 是一个只在一半情况下有 `type` 的模板:

<!-- cpp-check: std=c++11 headers=type_traits -->
```cpp
template<bool Test, class T = void>
struct enable_if {};                    // Test == false: 没有 type

template<class T>
struct enable_if<true, T> {             // Test == true: 有 type = T
    using type = T;
};

template<bool Test, class T = void>
using enable_if_t = typename enable_if<Test, T>::type;
```
<!-- cpp-check-after:
static_assert(std::is_same<enable_if<true, int>::type, int>::value, "enabled specialization");
-->

关键在 `enable_if_t<false, int>`: 它要访问一个不存在的 `type`, 于是**替换失败**。在函数签名里, 这个失败只让该候选出局

### 按条件开关重载（下例使用 C++17 简写）

```cpp
template<typename T>
std::enable_if_t<std::is_integral_v<T>, std::string>
classify(T) { return "integral"; }

template<typename T>
std::enable_if_t<std::is_floating_point_v<T>, std::string>
classify(T) { return "floating"; }

classify(42);     // "integral"
classify(3.14);   // "floating"
```

每次调用时, 只有条件为真的那个版本存活, 另一个版本的 `enable_if_t` 替换失败而被丢弃

### 两种常见位置

`enable_if` 可以放在返回类型, 也可以作为额外的模板参数:

```cpp
// 方式一: 返回类型
template<typename T>
std::enable_if_t<std::is_integral_v<T>, T> f(T x);

// 方式二: 额外模板参数(默认值)
template<typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
void g(T x);
```

方式二的优势是**不影响返回类型**, 构造函数、运算符等没有返回类型的地方必须用这种方式

### void_t: 探测某个表达式是否合法（标准别名自 C++17）

`std::void_t<Ts...>` 把所有参数变成 `void`。配合偏特化, 可以探测「某个表达式能不能编译」:

```cpp
// 默认: 没有 size 成员
template<typename T, typename = void>
struct has_size : std::false_type {};

// 偏特化: 若 decltype(...).size() 合法, 就匹配这一版
template<typename T>
struct has_size<T, std::void_t<decltype(std::declval<T>().size())>>
    : std::true_type {};

has_size<std::vector<int>>::value;   // true
has_size<int>::value;                 // false
```

这是 detection idiom 的常见手法；C++11 可自定义 template<class...> using void_t = void，并使用 enable_if<...>::type 和 ::value；enable_if_t 自 C++14，标准 void_t 和这里的 _v 自 C++17, 也是 实验性 std::experimental::is_detected（Library Fundamentals TS，并非 C++17 正式 std 接口） 的基础

### 探测成员类型

```cpp
template<typename T, typename = void>
struct has_value_type : std::false_type {};

template<typename T>
struct has_value_type<T, std::void_t<typename T::value_type>>
    : std::true_type {};

has_value_type<std::vector<int>>::value;   // true(容器有 value_type)
has_value_type<int>::value;                 // false
```

## 二、真实案例 - STL 中的 SFINAE

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/xtr1common`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/xtr1common))

### enable_if 的定义本体

标准库里 `enable_if` 的全部实现就在这里 —— 一个主模板(空)加一个偏特化:

```cpp
// MSVC STL · stl/inc/xtr1common (有删节)
template <bool _Test, class _Ty = void>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS enable_if {}; // no member "type" when !_Test

template <class _Ty>
struct enable_if<true, _Ty> { // type is _Ty for _Test
    using type = _Ty;
};

_EXPORT_STD template <bool _Test, class _Ty = void>
using enable_if_t = typename enable_if<_Test, _Ty>::type;
```

注释写得很直白: `no member "type" when !_Test`。没有 `type` 成员, 于是 `typename enable_if<false, T>::type` 就是替换失败 —— 整个 SFINAE 机制就建立在这一个「没有成员」上

### void_t 的定义只有一个 using

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
_EXPORT_STD template <class... _Types>
using void_t = void;
```

就一行。它的力量不来自实现, 而来自「参数包里的类型实例化会触发替换」这条规则 —— 如果参数包中的某个类型表达式非法, `void_t<...>` 的替换就失败

### 用 void_t 做能力探测

标准库判断两个类型能否 `swap`, 用的正是 void_t 探测:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
template <class _Ty1, class _Ty2, class = void>
struct _Swappable_with_helper : false_type {}; // swap(declval<_Ty1>(), declval<_Ty2>()) is not valid

template <class _Ty1, class _Ty2>
struct _Swappable_with_helper<_Ty1, _Ty2, void_t<decltype(swap(_STD declval<_Ty1>(), _STD declval<_Ty2>()))>>
    : true_type {}; // swap(declval<_Ty1>(), declval<_Ty2>()) is valid
```

两个注释直接点明了机制: 表达式非法 → 偏特化不匹配 → 回落 `false_type`; 表达式合法 → 匹配偏特化 → `true_type`。这是 `std::is_swappable` 的实现基础

> 小结: SFINAE 是「用替换失败当作条件判断」的技巧. 标准库的类型萃取几乎全部建立在它之上 —— `is_swappable`、`is_constructible`、`is_convertible` 等等, 本质都是「试着编译一下, 失败就是 false」

## 三、注意事项

### 条件必须依赖模板参数

```cpp
template<typename T>
std::enable_if_t<std::is_integral_v<T>, T> f(T x);   // ok

// template<typename T>
// std::enable_if_t<false, T> g(T x);                // 硬错误: 不依赖 T
```

如果条件不依赖模板参数, 那么「替换失败」发生在所有实例化之前, 就成了硬错误。这是新手最常踩的坑

### 替换失败只发生在「直接上下文」

SFINAE 只覆盖模板参数替换**立即涉及**的类型和表达式。如果失败发生在更深的地方(比如实例化一个类的成员), 那就是硬错误:

```cpp
template<typename T>
void f(typename T::type);    // T::type 不存在 → SFINAE(直接上下文)

template<typename T>
void g(T x) { typename T::type y; }  // T::type 不存在 → 硬错误(函数体内)
```

### 报错信息依然很难读

SFINAE 让「候选被丢弃」变成了静默行为, 于是当**所有**候选都失败时, 报错只说「没有匹配的函数」, 完全看不到原因。这也是 C++20 引入 concepts 的主要动机 —— 约束失败会明确告诉你哪一条不满足

### enable_if 会让签名变丑

```cpp
template<typename T, typename std::enable_if<std::is_integral_v<T>, int>::type = 0>
void f(T);
```

这种写法在真实代码里很常见, 但可读性极差。C++17 的 `if constexpr` 和 C++20 的 `requires` 都能让同样的事清晰很多

### C++17 之后优先用新工具

| 需求 | C++11 | C++17+ |
| --- | --- | --- |
| 函数体内按类型分派 | SFINAE / 标签分发 | `if constexpr` |
| 限制重载参与决议 | `enable_if` | `requires`(C++20) |
| 探测成员是否存在 | `void_t` 偏特化 | `requires` 表达式(C++20) |

## 四、练习代码

### 练习代码主题

- 0 - [enable_if — 按条件开关重载](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/21-sfinae/0.cpp)
- 1 - [void_t — 探测成员是否存在](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/21-sfinae/1.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker sfinae
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:SFINAE 是 C++98 就有的规则; `std::enable_if` / `std::void_t` 为 C++11 / C++17
> **后续优化**:
> - **C++17**:`if constexpr` 让函数体内的类型分派不再需要 SFINAE, 见 [if constexpr](../cpp17/01-if-constexpr.md)
> - **C++17**:`std::void_t` 正式进入标准库(之前要自己写)
> - **C++20**:概念与 `requires` 表达式, 让约束表达和错误信息大幅改善
>
> **教学提示**:本课讲的是 C++11 的手法。现代代码里, 能用 `if constexpr` / `requires` 的地方就不必再用 SFINAE

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
