<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./18-lambda.html
[English]: ../en/cpp11/18-lambda.html

# lambda 表达式

lambda 表达式是 C++11 引入的一种**就地定义匿名函数**的语法: `[捕获](参数) -> 返回类型 { 函数体 }`. 它把「写一个只在一个地方用一次的小函数」从「必须起名字、放到命名空间层级或类里」变成了一个**表达式**

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/lambda) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/18-lambda.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/18-lambda/0.cpp) |  |

**为什么引入?**

- STL 算法的判据(谓词)通常只在一处使用, 却要为了它单独写一个函数或函数对象类
- 函数对象要写完整的 `struct` + `operator()`, 样板代码远多于逻辑本身
- 想在回调里访问当前作用域的局部变量, 传统写法只能靠 `std::bind` 或者手工打包参数

**和函数对象 / 函数指针的区别?**

- **函数指针** —— 无状态, 不能携带捕获的数据
- **函数对象** —— 能携带状态, 但要显式写一个类
- **lambda** —— 自动生成一个闭包类, 捕获列表就是它的成员变量; 用 `auto` 接住即可, 无需命名类型

## 一、基础用法和场景

### 最简形式

```cpp
auto square = [](int x) {
    return x * x;
};

square(7);    // 49
```

方括号是**捕获列表**(这里为空), 圆括号是参数列表, 花括号是函数体。返回类型可省略, 由 `return` 语句推导

### 显式指定返回类型

lambda 用尾置语法指定返回类型:

```cpp
auto cast_to_int = [](double a, double b) -> int {
    return static_cast<int>(a + b);
};

cast_to_int(1.5, 2.5);   // 4
```

注意必须是 `-> int` 这种形式, lambda 没有「把返回类型写在前面」的位置

### 无捕获 lambda 可转成函数指针

```cpp
auto square = [](int x) { return x * x; };
int (*fp)(int) = square;      // ok: 无捕获

auto with_capture = [n = 1](int x) { return x + n; };
// int (*fp2)(int) = with_capture;   // 错误: 有捕获就不能转
```

这条性质让 lambda 能传给 C 风格的回调接口

### 立即调用(IIFE)

定义完马上执行, 常用于「把一段计算包成一个表达式」:

```cpp
int v = [](int x) { return x + 1; }(41);   // 42
```

### 与 STL 算法配合

这是 lambda 最常见、也最能体现价值的用法:

```cpp
std::vector<int> v { 1, 2, 3, 4, 5, 6 };

auto it = std::find_if(v.begin(), v.end(), [](int x) {
    return x % 2 == 0;
});

*it;    // 2
```

判据就地写在调用处, 读代码时不需要跳出去看另一个函数

## 二、捕获列表

捕获列表决定 lambda 内部能看到哪些外部变量、以什么方式看到

### 按值捕获

```cpp
int a = 1;
auto f = [a]() { return a + 10; };

f();      // 11
a = 100;
f();      // 仍然是 11 —— 捕获的是拷贝
```

### 按引用捕获

```cpp
int b = 1;
auto g = [&b]() { b += 10; };

g();
b;        // 11 —— 直接改的是外部变量
```

引用捕获要特别注意**生命周期**: lambda 存活时间超过被捕获变量时, 引用会悬垂

### 全部捕获

```cpp
int x = 1, y = 2;

auto by_val = [=]() { return x + y; };   // 所有用到的变量按值
auto by_ref = [&]() { x += y; };          // 所有用到的变量按引用
```

`[=]` / `[&]` 会捕获**函数体里实际用到**的变量, 而不是当前作用域的全部变量

### mutable: 修改按值捕获的副本

默认情况下 lambda 的 `operator()` 是 `const` 的, 所以不能修改按值捕获的成员。加 `mutable` 解除这个限制:

```cpp
int c = 1;
auto counter = [c]() mutable { return ++c; };

counter();   // 2
counter();   // 3
c;           // 仍然是 1
```

这在需要「带状态的回调」时很有用 —— 状态属于 lambda 自身, 不影响外部

### 捕获 this

在成员函数里写 lambda 时, 可以用 `[this]` 捕获当前对象指针, 从而访问成员:

```cpp
class Widget {
    int value_ = 10;
public:
    auto reader() {
        return [this]() { return value_; };
    }
};
```

C++11 里推荐写 `[this]` 而不是 `[=]`, 因为后者在成员函数中会隐式捕获 `this`, 意图不明确

## 三、真实案例 - STL 中的 lambda

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/ostream `](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/ostream));`_STD` 等为库内部宏, 阅读时可忽略

### 用 lambda 表达「临时的小策略」

`ostream` 在实现换行输出时, 需要根据控制台类型选一条路径。两条路径都是一次性逻辑, 用 lambda 就地定义并作为参数传递:

```cpp
// MSVC STL · stl/inc/ostream (有删节)
const auto _Unicode_console = [](const __std_unicode_console_handle _Console_handle) static {
    return __std_print_newline_only_to_unicode_console(_Console_handle);
};

const auto _Fallback = [&] { return _STD _Print_newline_only_nonunicode(_Ostr); };

return _STD _Do_on_maybe_unicode_console(_Ostr, _Unicode_console, _Fallback);
```

两个细节值得注意:

- 第一个 lambda 无捕获, 是纯函数, 可以自由传递
- 第二个用 `[&]` 捕获了 `_Ostr` —— 它需要访问当前函数的参数

如果不用 lambda, 这两个小函数就得提升到命名空间层级, 或者写成一个带成员变量的函数对象类. 它们只在 `_Print_newline_only_unicode` 里用一次, 提到外面只会让代码更难追踪

> 小结: lambda 的核心价值不是「省一个函数名」, 而是**让逻辑和它被使用的位置重合**。标准库内部大量使用它, 正是因为很多辅助逻辑天然属于「某一次调用」

## 四、注意事项

### 闭包类型无法写出名字

每个 lambda 表达式产生一个**独一无二的匿名类型**。虽然可以写 `auto f = [](int){};`, 但无法写出 `auto` 背后的类型名:

```cpp
auto f = [](int x) { return x; };
// 无法写出 f 的类型
```

需要具名类型时, 用 `std::function` 装箱(有额外开销):

```cpp
std::function<int(int)> f = [](int x) { return x; };
```

### 引用捕获的悬垂问题

```cpp
auto make_lambda() {
    int local = 1;
    return [&local]() { return local; };   // 危险: local 已销毁
}
```

这是 lambda 最容易引发的 bug。返回 lambda 时, 按值捕获才安全

### 有捕获的 lambda 不能转函数指针

只有**无捕获**的 lambda 才能隐式转成函数指针。需要传给 C 接口又必须带状态时, 通常要靠 `void* user_data` 参数手工传递

### const 默认性

lambda 的 `operator()` 默认是 `const` 的。想修改捕获的副本必须加 `mutable`; 而按引用捕获的对象本身可以被修改, 不需要 `mutable`

### C++11 的捕获能力有限

C++11 **不支持**初始化捕获(`[x = expr]`)、也不支持移动捕获。这两项是 C++14 引入的, 详见 [lambda 初始化捕获](../cpp14/03-lambda-init-capture.md)

## 五、练习代码

### 练习代码主题

- 0 - [lambda 基础 — 语法 / 函数指针 / 显式返回类型 / STL 配合](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/18-lambda/0.cpp)
- 1 - [捕获列表 — 按值 / 按引用 / mutable / [&]](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/18-lambda/1.cpp)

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
d2x checker lambda
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11
> **后续优化**:
> - **C++14**:初始化捕获 `[x = expr]`、移动捕获、泛型 lambda(`[](auto x)`), 见 [泛型 lambda](../cpp14/00-generic-lambdas.md) 与 [初始化捕获](../cpp14/03-lambda-init-capture.md)
> - **C++17**:`constexpr` lambda, 见 [constexpr lambda](../cpp17/09-constexpr-lambda.md)
> - **C++20**:模板 lambda `[]<typename T>(T x)`
> - **C++23**:`static operator()`, 无捕获 lambda 可不占 `this`
>
> **教学提示**:本课练习全部以 c++23 编译, 但只使用 C++11 的 lambda 语法

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
