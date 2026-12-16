<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./07-decltype-auto-forward.html
[English]: ../en/cpp14/07-decltype-auto-forward.html

# 对 auto&& 形参使用 decltype - decltype with auto&&

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

写转发函数时我们写 `std::forward<T>(x)` —— `T` 是模板参数。但**泛型 lambda 里没有可写的 `T`**, 于是完美转发似乎无从下手。答案是 `decltype(x)`: 它已经编码了「实参是左值还是右值」这个信息

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/lambda) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/07-decltype-auto-forward.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/07-decltype-auto-forward/0.cpp) |  |

**问题出在哪**

```cpp
auto f = [](auto x) { return func(normalize(x)); };
```

这个 lambda 展开成闭包类的模板 `operator()`:

```cpp
struct Closure {
    template<typename T>
    auto operator()(T x) const {        // 按值! x 是拷贝
        return func(normalize(x));
    }
};
```

两个问题:

1. `T x` 是按值参数对象：左值通常拷贝，xvalue 可以移动，prvalue 在 C++17 起可直接构造形参；原对象的引用关系没有保留
2. 即使改成 `T&&`, `x` 是具名变量, 在函数体内**永远是左值**

## 一、从 auto x 到 auto&& + decltype

### 第一步: 形参改成 auto&&

```cpp
auto f = [](auto&& x) { ... };
```

`auto&&` 是转发引用(规则同 `T&&`), 能同时绑左值和右值, 且值类别被编码进 `decltype(x)`:

| 实参 | `decltype(x)` |
| --- | --- |
| 左值 `int` | `int&` |
| 右值 `int` | `int&&` |

### 第二步: 用 decltype(x) 做转发实参

```cpp
auto f = [](auto&& x) {
    func(std::forward<decltype(x)>(x));
};
```

这就是完整答案。因为在模板函数里你会写 `std::forward<T>(x)`, 而 lambda 里没有 `T`, 对应的就是 `decltype(x)`

### 一步步验证效果

<!-- cpp-check: std=c++14 headers=utility mode=run -->
```cpp
int lvalue_calls = 0, rvalue_calls = 0;
void sink(int&) { ++lvalue_calls; }
void sink(int&&) { ++rvalue_calls; }

auto good = [](auto&& x) {
    sink(std::forward<decltype(x)>(x));
};

int main() {
int n = 1;
good(n);    // 命中 sink(int&)
good(2);    // 命中 sink(int&&)
return lvalue_calls != 1 || rvalue_calls != 1;
}
```

两个重载各被调用一次 —— 值类别被完整保留了

### 对比错误写法

```cpp
auto bad = [](auto x) {
    sink(std::move(x));       // 看起来「转成右值」了
};
```

`bad(1)` 确实会命中右值重载, 但被转成右值的是独立形参对象，原实参不一定发生过拷贝。而且 `bad(n)` 传左值时, 也会因为 `std::move` 而命中右值重载, **行为完全错误**

## 二、为什么 decltype 能工作

关键在于 `auto&&` 的推导规则([模板类型推导](../cpp11/24-template-type-deduction.md) 情景二):

```cpp
int a = 0;

auto&& r1 = a;    // 绑左值 → r1 的类型是 int&
auto&& r2 = 1;    // 绑右值 → r2 的类型是 int&&
```

而 `decltype(变量)` 返回**声明类型**, 所以:

- `decltype(r1)` = `int&`
- `decltype(r2)` = `int&&`

`std::forward<T>` 的行为正是: `T` 是左值引用时返回左值, `T` 是右值引用/非引用时返回右值。所以把 `decltype(x)` 传给它, 值类别就被还原了。

注意这里**不需要**关心 `decltype(x)` 是 `int&&` 还是 `int` —— 两者都让 `forward` 返回右值

## 三、真实案例 - STL 中的同类模式

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/xpolymorphic_allocator.h`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/xpolymorphic_allocator.h));`_STD` 等为库内部宏, 阅读时可忽略

### 用 decltype 转发参数包

下段摘自 [`xpolymorphic_allocator.h`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/xpolymorphic_allocator.h#L288-L297)，保留实际捕获、返回与构造表达式；外围的 apply 调用和其他构造分支省略：

```cpp
[_Ptr](auto&&... _Construct_args) {
    return ::new (const_cast<void*>(static_cast<const volatile void*>(_Ptr)))
        _Uty(_STD forward<decltype(_Construct_args)>(_Construct_args)...);
}
```

`_Ptr` 是构造目标指针，按值捕获；形参包通过 std::forward<decltype(...)> 传递给目标类型。不能改成只捕获 this 却继续使用未捕获的局部 _Ptr。

## 四、注意事项

### 形参必须是 auto&&

如果写成 `auto x`(按值), `decltype(x)` 就是一个普通类型, 无法表达值类别:

```cpp
auto wrong = [](auto x) {
    std::forward<decltype(x)>(x);   // 无意义: decltype(x) 是 int, forward 返回右值
};
```

写成 `auto&` 也不行 —— 那就只能绑定左值了

### 别漏掉 std::forward

```cpp
auto no_forward = [](auto&& x) {
    sink(x);        // x 是具名变量 → 永远命中左值重载
};
```

`auto&&` 只解决了「能否绑定」, 值类别要靠 `std::forward` 才能传递出去

### decltype(auto) 是另一件事

`decltype(auto)` 用于**推导返回类型**; 本章讲的是把 `decltype(x)` 作为 `std::forward` 的**模板实参**。两者名字相近, 用途完全不同 —— 前者见 [decltype(auto)](./01-decltype-auto.md)

### 与 C++20 模板 lambda 的对比

C++20 允许显式写模板参数:

```cpp
auto f = []<typename T>(T&& x) {
    return std::forward<T>(x);      // 可以直接写 T 了
};
```

这比 `decltype` 版本可读性更好, 但在 C++14/17 中 `decltype(x)` 是唯一选择

### 参数包版本

转发参数包时用 `decltype(参数包)`:

```cpp
auto f = [](auto&&... args) {
    target(std::forward<decltype(args)>(args)...);
};
```

注意 `...` 必须放在 `forward<...>` 外面 —— 它对整个表达式做展开

## 五、练习代码

### 练习代码主题

- 0 - [auto&& + decltype — 按值丢失值类别 / decltype 还原 / 参数包转发](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/07-decltype-auto-forward/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker decltype-auto-forward
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:泛型 lambda 与 `decltype` 为 C++11 / C++14
> **后续优化**:
> - **C++14**:泛型 lambda 让 `auto&&` 形参可用, 本章套路成立
> - **C++20**:模板 lambda `[]<typename T>(T&& x)`, 可以直接写 `T`, 不必再用 `decltype`
> - **C++23**:`static operator()` 让无捕获 lambda 更轻量
>
> **教学提示**:本课前置章节是 [完美转发](../cpp11/20-perfect-forwarding.md) 与 [decltype(auto)](./01-decltype-auto.md)

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
