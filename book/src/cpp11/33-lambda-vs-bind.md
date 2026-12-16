<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./33-lambda-vs-bind.html
[English]: ../en/cpp11/33-lambda-vs-bind.html

# 优先 lambda 而非 std::bind - lambda over bind

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`std::bind` 在 C++11 之前是标准库的一部分(来自 TR1), 很多程序员有多年使用经验。但 C++11 的 lambda **几乎在所有方面都更好**: 更容易读、更灵活、更不容易出错

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/functional/bind) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/33-lambda-vs-bind.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/33-lambda-vs-bind/0.cpp) |  |

**为什么 lambda 更好**

1. **更易读**: lambda 里就是普通函数调用, 实参流向一目了然; `bind` 要读者在脑内映射 `_1` / `_2`
2. **延迟求值**: lambda 体内的一切都在调用时才执行; `bind` 会**立即**求值非占位符表达式
3. **能表达更多**: lambda 可以写任意语句; `bind` 只能做「调用某个可调用对象」
4. **就地表达逻辑**：lambda 可直接包含语句；lambda 与 bind 返回对象都能用 auto/decltype 保存或描述

## 一、可读性对比

### lambda 版本

<!-- cpp-check: std=c++11 headers=type_traits -->
```cpp
void set_alarm(int hours, int minutes);

auto alarm_l = [](int minutes) {
    set_alarm(7, minutes);      // 一眼看出: 7 固定, minutes 是实参
};
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(alarm_l(30)), void>::value, "callback signature");
-->

读者看到 `set_alarm(7, minutes)` 就知道发生了什么

### bind 版本

```cpp
using namespace std::placeholders;
auto alarm_b = std::bind(set_alarm, 7, _1);
```

读者需要做三步推理:

1. `_1` 是占位符, 代表调用时的第一个实参
2. 它在 `bind` 参数列表里处于第 2 个位置
3. 所以它对应 `set_alarm` 的第 2 个形参

这还是最简单的情形。占位符一多, 这个映射就非常容易搞错

## 二、延迟求值: 最隐蔽的差异

这是 `std::bind` 最容易出错的地方, 而且**不会报错**, 只是行为不对。

### 问题演示

```cpp
int now();              // 返回当前时间戳
void log_value(int);

auto bound = std::bind(log_value, now());
```

`now()` 会在**调用 `std::bind` 的那一刻**执行, 结果被存进绑定对象。之后每次调用 `bound()` 用的都是那个旧时间。

而 lambda 版本:

```cpp
auto lambda = [] { log_value(now()); };
```

`now()` 在**每次调用 lambda 时**执行。这才是通常想要的行为。

### 为什么 bind 会立即求值

因为 `bind` 的参数就是普通的函数实参 —— 实参在函数调用前求值, 这是 C++ 的基本规则。`bind` 只对**占位符**特殊处理, 其它表达式一律立即求值

### 要让 bind 延迟, 必须嵌套

```cpp
auto bound_lazy = std::bind(log_value, std::bind(now));
```

理解这段代码需要知道「`bind` 的返回值本身是可调用对象, 所以可以作为另一个 `bind` 的参数被延迟调用」。这比 lambda 复杂得多, 而且 C++11 下 `std::bind` 的嵌套还会遇到其它问题

## 三、其它劣势

### 重载函数名无法直接 bind

```cpp
int processVal(int);
int processVal(int, int);

auto f = std::bind(processVal, _1);    // 错误: 无法确定是哪个重载
```

必须显式转成函数指针:

```cpp
auto f = std::bind(static_cast<int(*)(int)>(processVal), _1);
```

lambda 版本则可以直接在体内调用, 编译器自动选重载:

```cpp
auto f = [](int v) { return processVal(v); };   // ok
```

### 无法写出返回类型

`std::bind` 的返回类型是未规定的实现定义类型, 无法命名。可通过 auto/decltype 描述，必要时也可类型擦除；不能以“无法直接命名实现类型”为由断言不能在头文件声明接口

### 传参方式难以控制

`bind` 默认按值保存实参, 想按引用必须用 `std::ref`:

```cpp
std::bind(f, std::ref(counter));    // 少了 ref 就是拷贝
```

lambda 的捕获列表则把这一点写在明面上:

```cpp
[&counter] { f(counter); }
```

### 表达式与占位符混用容易出错

`bind` 的参数位置既可能是「固定值」又可能是「占位符」, 还可能被当作「要延迟调用的子表达式」。三种语义混在一个语法里, 读者必须靠记忆去区分

## 四、真实案例 - STL 中 lambda 的广泛应用

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/chrono`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/chrono));`_STD` 等为库内部宏, 阅读时可忽略

### 现代标准库里 lambda 无处不在, bind 几乎绝迹

在 MSVC STL 的现代代码中, 你能看到大量 lambda 用于「就地定义小函数」, 但几乎找不到 `std::bind` 的使用:

```cpp
// MSVC STL · stl/inc/chrono (有删节)
static constexpr unsigned int fractional_width = [] {
    // Returns the number of fractional digits of _Num / _Den in the range [0, 18].
```

这是一个立即调用的 constexpr lambda, 用于在编译期算出一个静态成员。lambda 直接承载这段局部计算，表达更直观。bind 可以包装执行计算的可调用对象，且从 C++20 起支持 constexpr；不应声称它原则上无法参与这种计算。

### chrono 里的延迟求值

```cpp
// MSVC STL · stl/inc/chrono (有删节)
_EXPORT_STD using namespace literals::chrono_literals;
```

时间字面量(`1h`、`30s`)配合 lambda 使用时, 表达式的求值时机完全由 lambda 的调用时机决定。如果换成 `bind`, 就必须非常小心地把所有需要延迟的表达式都包一层 `std::bind`, 否则会得到「在错误的时间算出错误的值」这种最难排查的 bug

> 小结: `std::bind` 在 C++11 之后基本已经成为历史包袱. 它在 lambda 出现之前是必要的工具, 但现在几乎每一种用法都能被 lambda 写得更清楚. 唯一还经常见到 `bind` 的地方是**遗留代码**

## 五、注意事项

### 什么时候 bind 还能用?

几乎没有。两种边缘情况:

1. 需要**部分应用**并保存, 且不能写出 lambda(比如泛型代码里无法得知参数个数)
2. 维护既有代码时

即便如此, C++14 的泛型 lambda 加上参数包也能覆盖大多数这类场景

### std::bind_front（C++20）/ bind_back（C++23）

C++20 引入 std::bind_front，C++23 引入 std::bind_back, 它们只绑定前缀/后缀参数, **不做占位符重排**。这消除了 `bind` 最令人困惑的部分, 在需要「部分应用」时比 lambda 略简洁:

```cpp
auto f = std::bind_front(set_alarm, 7);   // C++20
```

但即便如此, 语义比 lambda 隐晦, 默认仍推荐 lambda

### 占位符需要命名空间

```cpp
using namespace std::placeholders;
```

漏掉这行会得到莫名其妙的编译错误。lambda 没有这个问题

### constexpr 支持取决于版本

std::bind 自 C++20 起支持 constexpr，满足相关条件时可以参与常量求值。lambda 的相应能力始于 C++17， 见 [constexpr lambda](../cpp17/09-constexpr-lambda.md)

C++20 的 constexpr bind 可用一个完整示例检查：

<!-- cpp-check: std=c++20 reject=c++17 -->
```cpp
#include <functional>
constexpr int twice(int n) { return n * 2; }
constexpr auto bound = std::bind(twice, std::placeholders::_1);
static_assert(bound(21) == 42, "constexpr bind");
```

### 迁移建议

把 `std::bind` 改写成 lambda 时, 注意两点:

1. 原来立即求值的表达式, 在 lambda 里会变成延迟求值 —— 这通常是**想要的**, 但要确认
2. 原来按值保存的实参, 要改成按值捕获; 按引用(`std::ref`)的改成 `[&x]`

## 六、练习代码

### 练习代码主题

- 0 - [lambda vs bind — 可读性 / 延迟求值 / 嵌套 bind](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/33-lambda-vs-bind/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker lambda-vs-bind
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:`std::bind` 来自 TR1(C++11 正式纳入); lambda 为 C++11
> **后续优化**:
> - **C++14**:泛型 lambda, 可以 `[](auto&& x)` 转发, 进一步取代 bind
> - **C++20**:std::bind_front 和 constexpr std::bind；**C++23**:std::bind_back
> - **C++23**:`std::bind_back` 完善, 静态 `operator()` 让无捕获 lambda 更轻
>
> **教学提示**:本课练习演示了 `std::bind` 的立即求值陷阱 —— 这是从 bind 迁移到 lambda 时最容易踩的坑

## 七、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
