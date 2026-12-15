<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./01-if-constexpr.html
[English]: ../en/cpp17/01-if-constexpr.html

# if constexpr - 编译期分支

`if constexpr` 是 C++17 引入的编译期条件语句. 它的条件和普通 `if` 一样写, 但**未被选中的分支在模板实例化时被完全丢弃**, 不参与编译. 这一条差别让「按类型选择实现」的泛型代码从「必须用标签分发或特化」变成了一个普通的 if 语句

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/if#Constexpr_if) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/01-if-constexpr.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/01-if-constexpr/0.cpp) |  |

**为什么引入?**

- 泛型代码里经常需要「T 是整型走这条路, 否则走那条路」, C++14 只能用 SFINAE、标签分发或全特化来表达, 又长又难读
- 普通 `if` 在模板里没用: 两支代码**都必须能编译**, 于是当 `T = int` 时 `x.size()` 那一支会直接报错
- `std::enable_if` 那一套把逻辑写在签名里, 与函数体的实际分支脱节

**和普通 if 的区别?**

- 普通 `if` —— 两支都会被编译, 只是运行时可能不执行其中一支
- `if constexpr` —— 条件在编译期求值, **只有被选中那一支会被实例化**, 另一支连语法检查之外的一切都不做
- 条件必须是常量表达式(通常依赖模板参数), 用运行时变量做条件会报错

## 一、基础用法和场景

### 按类型选择实现

```cpp
template<typename T>
std::size_t describe(const T& x) {
    if constexpr (std::is_integral_v<T>) {
        return 1;              // T 是整型时只有这一支被实例化
    } else {
        return x.size();       // 整型时这一行根本不会被编译
    }
}

describe(42);                        // 1
describe(std::string("hello"));      // 5
describe(std::vector<int>{1,2,3});   // 3
```

如果把 `if constexpr` 换成 `if`, 第一次调用 `describe(42)` 就会编译失败 —— 因为 `int` 没有 `.size()`

### 多分支: else if constexpr

```cpp
template<typename T>
std::string kind() {
    if constexpr (std::is_integral_v<T>) {
        return "integral";
    } else if constexpr (std::is_floating_point_v<T>) {
        return "floating";
    } else if constexpr (std::is_pointer_v<T>) {
        return "pointer";
    } else {
        return "other";
    }
}
```

这一串 `else if constexpr` 本质上就是编译期的 switch —— 每个分支只在对应类型下才被检查, 于是分支里可以放心写只有该类型才有的成员

### 在函数体里做编译期断言

```cpp
template<typename T>
void process(T& x) {
    if constexpr (std::is_copy_assignable_v<T>) {
        T copy = x;            // 只有可拷贝时才写这段
        (void)copy;
    } else {
        static_assert(std::is_move_assignable_v<T>,
                      "至少得能移动赋值, 否则无法处理");
    }
}
```

### 与「运行期 if」写在一起

`if constexpr` 和普通 `if` 可以混用, 形成「编译期筛类型、运行期筛值」的两层结构:

```cpp
template<typename T>
void dump(const T& x) {
    if constexpr (std::is_arithmetic_v<T>) {
        if (x > 0) {                       // 运行期条件
            std::cout << "positive\n";
        }
    } else {
        std::cout << "non-arithmetic\n";
    }
}
```

## 二、真实案例 - STL 中的 if constexpr

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/type_traits`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits));`_Strat` / `_Invoker1` 等为库内部名字, 阅读时可忽略

### std::invoke 的策略分发

`std::invoke` 要处理「普通可调用对象 / 成员函数指针 / 成员数据指针 / reference_wrapper」等多种情况. C++17 之前这需要用一堆重载和 SFINAE 来分发; 现在是一串 `if constexpr`:

```cpp
// MSVC STL · stl/inc/type_traits (有删节)
constexpr auto _Strat = _Invoker1<_Callable, _Ty1>::_Strategy;
if constexpr (_Strat == _Invoker_strategy::_Functor) {
    return static_cast<_Callable&&>(_Obj)(static_cast<_Ty1&&>(_Arg1), static_cast<_Types2&&>(_Args2)...);
} else if constexpr (_Strat == _Invoker_strategy::_Pmf_object) {
    return (static_cast<_Ty1&&>(_Arg1).*_Obj)(static_cast<_Types2&&>(_Args2)...);
} else if constexpr (_Strat == _Invoker_strategy::_Pmf_refwrap) {
    return (_Arg1.get().*_Obj)(static_cast<_Types2&&>(_Args2)...);
} else if constexpr (_Strat == _Invoker_strategy::_Pmf_pointer) {
    return ((*static_cast<_Ty1&&>(_Arg1)).*_Obj)(static_cast<_Types2&&>(_Args2)...);
} else if constexpr (_Strat == _Invoker_strategy::_Pmd_object) {
    return static_cast<_Ty1&&>(_Arg1).*_Obj;
} else {
    // ...
}
```

关键点在于每个分支里用的语法(`.*`、`->*`)只有对应类型才合法。如果这是普通 `if`, 编译器会尝试编译全部五个分支, 对于任何一种实际类型都会有四个分支是错的 —— 整个函数无法实例化. `if constexpr` 让「只有匹配的那一支被编译」, 这是它在这里不可替代的原因

> 小结: `if constexpr` 是泛型编程从「签名字符汤」走向「函数体里的普通条件语句」的分水岭. 标准库在 C++17 后大量用它重写原本需要 SFINAE 的分发逻辑

## 三、注意事项

### 条件必须是常量表达式

```cpp
int n = 5;

if constexpr (n > 0) { }     // error: n 不是常量表达式
if constexpr (sizeof(int) > 2) { }   // ok
```

这是它与普通 `if` 最直接的语法差异。想让条件依赖运行期值, 用普通 `if`

### 丢弃的分支仍然需要语法正确

`if constexpr` 丢弃的是**实例化**, 不是**解析**。被丢弃分支里的语法错误(括号不匹配之类)依然会报错, 只是依赖模板参数的名字查找不会进行:

```cpp
template<typename T>
void f() {
    if constexpr (std::is_integral_v<T>) {
        int x = 1;
    } else {
        // 这里写 int x = ; 依然会报语法错误
    }
}
```

被跳过的分支里如果引用了不存在的类型/成员, 只要它依赖于模板参数, 就不会报错; 但如果引用的是非依赖名字, 依然会检查

### 函数模板之外用处有限

`if constexpr` 在非模板函数里也能写, 但条件必须是编译期常量, 于是它只是「一个更啰嗦的 `#if`」—— 通常没有意义。它的价值集中在**模板内部**

### 不要在丢弃分支里做副作用假设

被丢弃分支的代码根本不会执行, 也不会被实例化。依赖「某个分支一定跑过」来初始化状态是危险的 —— 尤其在 `else` 里做 `static_assert` 时, 要确认那个 `else` 真的会在某些实例化下存在

### 与概念(C++20)的分工

C++20 的 `requires` 约束可以在**签名层面**做类似的分发, 有时比 `if constexpr` 更清晰。经验法则:

- 影响「这个重载是否参与重载决议」→ 用 `requires`
- 影响「同一个函数内部不同分支的实现」→ 用 `if constexpr`

## 四、练习代码

### 练习代码主题

- 0 - [编译期分支 — 按类型选择实现](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/01-if-constexpr/0.cpp)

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
d2x checker if-constexpr
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
