<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./05-generic-lambda-pack.html
[English]: ../en/cpp14/05-generic-lambda-pack.html

# 泛型 lambda 与参数包 - generic lambda with parameter pack

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

C++14 的泛型 lambda 让参数可以用 `auto`, 而 `auto` 同样可以用在**参数包**上: `[](auto... xs)`. 于是 lambda 获得了完整的变参能力 —— 任意个数、任意类型的参数, 都能被一个 lambda 接收

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/lambda) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/05-generic-lambda-pack.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/05-generic-lambda-pack/0.cpp) |  |

**为什么引入?**

- 变参函数模板在 C++11 就已经有了, 但 lambda 的 `operator()` 不能是模板, 于是 lambda 拿不到这个能力
- 「把任意个参数转发给某个函数」是回调、包装器、装饰器里的高频需求, 用 lambda 写不出来就只能退回函数对象类
- 泛型 lambda 允许 `operator()` 成为模板后, 参数包自然也应该能用

**和普通变参函数模板的区别?**

- 语法上等价: `[](auto... xs)` 展开后就是 `template<typename... Ts> auto operator()(Ts... xs)`
- 但 lambda 是**表达式**, 可以直接在需要的位置就地定义, 不需要在外面先声明一个函数模板
- 捕获列表仍然可用: `[threshold](auto... xs)` 既有状态又有变参

## 一、基础用法和场景

### 变参求和

<!-- cpp-check: std=c++17 reject=c++14 scope=main mode=run -->
```cpp
auto sum = [](auto... xs) {
    return (xs + ... + 0);     // 二元折叠, 空包时结果为 0
};

sum(1, 2, 3);       // 6
sum(1.5, 2.5);      // 4.0
sum();              // 0
```
<!-- cpp-check-after:
return sum() != 0 || sum(1, 2, 3) != 6 || sum(1.5, 2.5) != 4.0;
-->

`(xs + ... + 0)` 是折叠表达式(C++17 引入；必须在 C++17 或更新标准模式下使用 —— 见下方「注意事项」). 末尾的 `+ 0` 是不可省略的: 没有它就无法处理空参数包

### 统计参数个数

`sizeof...` 可以直接作用于 lambda 的函数形参包:

```cpp
auto count = [](auto... xs) {
    return sizeof...(xs);
};

count();               // 0
count(1, 2, 3, 4);     // 4
```

### 全真判断

```cpp
auto all_true = [](auto... bs) {
    return (bs && ...);    // 一元右折叠
};

all_true(true, true, true);      // true
all_true(true, false, true);     // false
```

一元折叠的空包行为是「恒等元」:`&&` 折叠空包得 `true`, `||` 折叠空包得 `false`

### lambda 接收另一个 lambda

变参泛型 lambda 与普通泛型 lambda 可以自由组合, 这是写「高阶函数」最直接的方式:

```cpp
auto call_with_1_2 = [](auto f) {
    return f(1, 2);
};

call_with_1_2([](int a, int b) { return a + b; });   // 3
call_with_1_2(sum);                                   // 3
```

`call_with_1_2` 本身是泛型 lambda, 它接受任何可以用两个参数调用的东西 —— 无论是普通 lambda 还是变参 lambda

### 带捕获的变参 lambda

捕获与参数包互不冲突:

```cpp
int offset = 100;

auto sum_with_offset = [offset](auto... xs) {
    return offset + (xs + ... + 0);
};

sum_with_offset(1, 2, 3);    // 106
```

## 二、真实案例 - STL 中的变参泛型 lambda

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/memory`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/memory));`_STD` 等为库内部宏, 阅读时可忽略

### 把任意构造参数转发给另一个构造过程

`make_shared` 的内部实现需要「把调用方给的任意个参数, 原样转发给元素的构造函数」。这里用的就是一个变参泛型 lambda:

```cpp
// MSVC STL · stl/inc/memory (有删节)
auto _Construct_fn = [this](auto&&... _Args_) {
    _STD _Construct_in_place(*_Ptr, _STD forward<decltype(_Args_)>(_Args_)...);
};
```

两个细节值得注意:

- `auto&&...` 而不是 `auto...` —— 转发引用才能保持参数的值类别(左值仍是左值)
- `forward<decltype(_Args_)>(_Args_)...` —— 对参数包逐个展开转发

这段代码在 C++11 里无法用 lambda 表达, 可在非局部作用域写带模板 operator() 的函数对象；局部类不能声明成员模板, 或者干脆把逻辑摊平到调用方. 变参泛型 lambda 让「就地定义一个接受任意参数的转发器」变成一行

> 小结: 泛型 lambda + 参数包, 本质是把「函数模板」降级成了一种可以随处书写的表达式. 标准库但凡需要「就地转发任意参数」, 用的都是这个组合

## 三、注意事项

### 折叠表达式是 C++17 的, 不是 C++14

严格说, `(xs + ... + 0)` 这个语法是 **C++17** 引入的折叠表达式。C++14 的变参 lambda 本身合法, 但展开参数包必须用递归或 `std::initializer_list` 技巧:

<!-- cpp-check: std=c++14 headers=type_traits,initializer_list mode=run -->
```cpp
// C++14 展开参数包的经典技巧
auto sum = [](auto... xs) {
    std::common_type_t<int, decltype(xs)...> total{}; // 数值求和：int 初值也支持空包
    (void)std::initializer_list<int>{ (total += xs, 0)... };
    return total;
};
```
<!-- cpp-check-after:
int main() { return sum() != 0 || sum(1, 2, 3) != 6 || sum(1.5, 2.5) != 4.0; }
-->

本课练习以 c++23 编译, 所以直接写折叠表达式没有障碍 —— 但要知道**历史上**变参 lambda 比折叠表达式早一个标准, 那时候展开包是件挺啰嗦的事

### 参数包不能有默认值

```cpp
// auto f = [](auto... xs = 1) { };   // error
```

和函数模板一致, 参数包不能带默认实参

### 空参数包要照顾

一元折叠 `(xs && ...)` 对空包返回 `true`, 但一元 + 折叠在空包时没有标准规定的结果，会编译错误:

```cpp
auto f = [](auto... xs) { return (xs + ...); };   // 空包调用 → 编译错误
auto g = [](auto... xs) { return (xs + ... + 0); }; // 空包 → 0
```

写变参工具时, 要么显式提供恒等元, 要么用 `static_assert(sizeof...(xs) > 0)` 明确拒绝空包

### 重载决议看不清 lambda 的类型

每个 lambda 表达式都有独一无二的闭包类型。想让它参与重载, 通常要转成 `std::function` 或者用 `auto` 参数接住 —— 不能靠「两个泛型 lambda 是否有同样签名」来区分

### 递归 lambda 的坑

变参 lambda 想递归调用自己, 不能直接写 `sum(...)` —— 闭包类型在定义内部还没出现。可用 C++14 的显式 self 参数，例如 [](auto&& self, int n) -> int { return n <= 1 ? 1 : n * self(self, n - 1); }；C++23 也可使用显式对象形参。std::function 只适合已知的固定签名

## 四、练习代码

### 练习代码主题

- 0 - [变参泛型 lambda — 求和 / 计数 / 全真判断 / 高阶调用](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/05-generic-lambda-pack/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker generic-lambda-pack
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++14(变参泛型 lambda)
> **后续优化**:
> - **C++17**:折叠表达式, 让展开参数包从递归变成一行(详见 [折叠表达式](../cpp17/05-fold-expressions.md))
> - **C++20**:模板 lambda `[]<typename... Ts>(Ts... xs)`, 可以显式命名类型参数, 不必让编译器推导
> - **C++23**:`static operator()`, 让无状态的变参 lambda 可以获得静态存储
>
> **教学提示**:本课练习同时用到了 C++17 的折叠表达式 —— 因为它是 c++23 编译下的自然写法. C++14 时代的展开技巧见「注意事项」一节

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
