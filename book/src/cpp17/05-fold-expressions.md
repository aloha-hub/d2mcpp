<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./05-fold-expressions.html
[English]: ../en/cpp17/05-fold-expressions.html

# 折叠表达式 - fold expressions

折叠表达式是 C++17 引入的语法, 用一个运算符把参数包「折」成一个值: `(xs + ...)` 得到「所有 xs 之和」. 在 C++17 之前, 展开参数包必须写递归基函数, 或者用 `std::initializer_list` 的花招 —— 折叠表达式把这些全部变成一行

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/fold) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/05-fold-expressions.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/05-fold-expressions/0.cpp) |  |

**为什么引入?**

- 变参模板展开参数包只有两个办法: 递归(需要终止函数), 或放进初始化列表(可读性差)
- 递归写法要为每个运算符写一遍, 且空参数包需要额外的重载
- 「把一堆值用一个运算符合起来」在数学和逻辑里都是基本操作, 却要用十几行来模拟

**和递归展开的区别?**

- 递归 —— 需要「终止条件 + 递归步骤」两个函数模板, 代码量随运算符数量线性增长
- 折叠 —— 一行表达式, 直接对应运算符的数学含义, 空包行为由折叠形式决定
- 折叠在编译期完全展开, 不产生递归函数调用

## 一、基础用法和场景

折叠表达式有四类形式:

| 形式 | 写法 | 展开含义 |
| --- | --- | --- |
| 一元右折叠 | `(pack op ...)` | `x1 op (x2 op (... op xN))` |
| 一元左折叠 | `(... op pack)` | `((x1 op x2) op ...) op xN` |
| 二元右折叠 | `(pack op ... op init)` | `x1 op (x2 op (... op init))` |
| 二元左折叠 | `(init op ... op pack)` | `((init op x1) op ...) op xN` |

### 求和

```cpp
template<typename... Ts>
auto sum(Ts... xs) {
    return (xs + ... + 0);      // 二元右折叠, 初值 0
}

sum(1, 2, 3);      // 6
sum();             // 0  ← 空包时返回初值
```

末尾的 `+ 0` 让空参数包也有意义。若写成一元形式 `(xs + ...)`, 空包调用会直接编译失败

### 逻辑判断

```cpp
template<typename... Ts>
bool all_true(Ts... bs) {
    return (bs && ...);          // 一元右折叠
}
```

一元折叠处理空包时使用运算符的**恒等元**: `&&` 得 `true`, `||` 得 `false`, `+` 不适用(没有恒等元), 这是它和二元折叠的关键差别

```cpp
all_true(true, true);    // true
all_true();              // true  ← && 的恒等元
```

### 逗号折叠: 按序产生副作用

逗号运算符的恒等元是 `void()`, 所以 `(f(x), ...)` 对空包完全没问题。这让「对每个参数做一件事」变得很自然:

```cpp
template<typename... Ts>
void print_all(Ts... xs) {
    ((std::cout << xs << ' '), ...);
}
```

注意必须用 `(expr, ...)` 而不是 `(expr + ...)` —— 逗号折叠的结果类型是 `void`, 这正是我们想要的

### 把参数包塞进容器

```cpp
std::vector<int> v;
auto push_all = [&v](auto... xs) {
    (v.push_back(static_cast<int>(xs)), ...);
};

push_all(10, 20, 30);   // v == {10, 20, 30}
```

这是 C++17 之后最常见的「一次性填充容器」写法, 替代了以前的 `initializer_list` 技巧

### 用折叠实现条件查找

```cpp
template<typename... Ts>
bool any_negative(Ts... xs) {
    return ((xs < 0) || ...);      // 有一个负数就为 true
}
```

## 二、真实案例 - STL 中的折叠表达式

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/mutex `](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/mutex));`_STD` 等为库内部宏, 阅读时可忽略

### scoped_lock 的析构: 对每个互斥量依次解锁

`std::scoped_lock` 可以一次锁住任意多个互斥量, 析构时要把它们**全部**解锁。这里的「全部」正是折叠表达式:

```cpp
// MSVC STL · stl/inc/mutex (有删节)
~scoped_lock() noexcept {
    _STD apply([](_Mutexes&... _Mtxes) static { (..., (void) _Mtxes.unlock()); }, _MyMutexes);
}
```

两个细节值得注意:

- `(..., (void) _Mtxes.unlock())` —— 逗号形式的**二元左折叠**, 效果就是「对参数包中每个元素调用一次 `unlock()`」
- 那个 `(void)` 强制转换 —— 让每个子表达式类型统一为 `void`, 因为折叠表达式要求所有操作数可运算

在 C++17 之前, 同样的逻辑得写成递归模板函数, 或者借助 `std::initializer_list` 的展开技巧. 折叠表达式让「对所有元素做同一件事」变成了直接可读的一行

> 小结: 折叠表达式把「参数包 → 单个值」这件事从模板技巧变成了普通运算符表达. 标准库但凡需要「对参数包整体施加一个运算符」, 用的都是它

## 三、注意事项

### 一元折叠的恒等元

不同运算符的一元折叠在空包下的结果:

| 运算符 | 空包结果 |
| --- | --- |
| `&&` | `true` |
| `\|\|` | `false` |
| `,` | `void()` |
| `+` / `*` 等 | **编译错误**(没有恒等元) |

所以 `(xs + ...)` 对空包不成立, 必须写成 `(xs + ... + 0)`

### 括号不能省

```cpp
// return xs + ... + 0;     // 错误: 需要外层括号
return (xs + ... + 0);      // 正确
```

折叠表达式本身必须整体包在一对圆括号里, 这是语法要求

### 逗号折叠的求值顺序

逗号运算符保证**从左到右**求值, 所以 `(f(x), ...)` 的参数顺序是确定的。这一点与函数实参求值顺序不确定不同 —— 需要有序副作用时, 逗号折叠是个可靠选择

### 两个运算符必须相同

二元折叠里 `op` 和 `op` 必须是同一个运算符, 不能写 `(xs + ... * 2)`

### 与 constexpr 配合

折叠表达式可以是 `constexpr` 的, 只要所有参与运算的值都是编译期常量。把折叠加进 `constexpr` 函数, 就能在编译期完成聚合计算:

```cpp
template<typename... Ts>
constexpr auto sum(Ts... xs) {
    return (xs + ... + 0);
}

static_assert(sum(1, 2, 3) == 6);
```

注意 `static_assert` 里不能直接写折叠表达式(它必须作用在参数包上), 要经由一个 `constexpr` 函数或变量模板中转

### 不要在折叠里塞复杂表达式

参数包展开后代码规模是 O(N), 如果每个子表达式本身很复杂, 编译时间和错误信息都会爆炸。折叠里最好只放简单运算或单个函数调用

## 四、练习代码

### 练习代码主题

- 0 - [折叠表达式 — 求和 / 全正判断 / 逗号折叠](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/05-fold-expressions/0.cpp)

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
d2x checker fold-expressions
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
