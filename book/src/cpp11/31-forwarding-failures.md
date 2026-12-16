<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./31-forwarding-failures.html
[English]: ../en/cpp11/31-forwarding-failures.html

# 完美转发失败的情形 - forwarding failures

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

完美转发在绝大多数情况下工作良好, 但有五类实参它**转发不了**。这些情形不会在简单测试里暴露, 往往在「代码看起来完全合理却编译不过或行为不对」时才被发现

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/forward) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/31-forwarding-failures.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/31-forwarding-failures/0.cpp) |  |

**完美转发要同时转发三样东西**

1. 对象本身
2. 它的类型
3. 它的**值类别**(左值 / 右值)与 cv 修饰

转发函数的标准形态:

```cpp
template<typename T>
void fwd(T&& param) {
    f(std::forward<T>(param));
}
```

失败发生在「编译器无法从实参推导出 `T`」, 或「推导出的 `T` 与直接调用 `f` 时不一致」

## 一、五种失败情形

### 情形一: 花括号实参

<!-- cpp-check: std=c++11 expect=fail headers=vector,utility diagnostic="deduc|matching" -->
```cpp
void f(const std::vector<int>&) {}
template<class T> void fwd(T&& value) { f(std::forward<T>(value)); }

int main() {
f({1, 2, 3});      // ok: 花括号隐式转换成 vector
fwd({1, 2, 3});    // 错误: 无法推导 T

}
```

原因: 标准规定「花括号初始化器传给未声明为 `std::initializer_list` 的模板形参」属于**非推导上下文**。`fwd` 的形参是 `T&&`, 编译器不知道 `{1,2,3}` 该是什么类型, 直接拒绝推导。

**解决**: 先落成具名变量

<!-- cpp-check: std=c++11 headers=vector,utility,initializer_list mode=run -->
```cpp
void f(const std::vector<int>&) {}
template<class T> void fwd(T&& value) { f(std::forward<T>(value)); }
int main() {
auto il = {1, 2, 3};   // std::initializer_list<int>
fwd(il);                // ok

}
```

有意思的是 `auto il = {1,2,3}` 能推导成功(得到 `initializer_list`), 因为 `auto` 对花括号有特殊规则 —— 见 [模板类型推导](./24-template-type-deduction.md)

### 情形二: 0 或 NULL 作空指针

```cpp
fwd(0);      // T 推导为 int, 不是 int*
fwd(NULL);   // 同理, 推导成整数类型
```

类型推导会把 `0` / `NULL` 当成整数, 于是转发出去的是 `int` 而不是指针。

**解决**: 用 `nullptr`

```cpp
fwd(nullptr);   // T 推导为 std::nullptr_t, 能转成任何指针类型
```

### 情形三: 仅有声明的静态 const 整型成员

```cpp
struct Widget {
    static const std::size_t MinVals = 28;   // 只有声明
};

f(Widget::MinVals);       // ok: 编译器直接把 28 用上
fwd(Widget::MinVals);     // C++11: 链接错误
```

原因: 按引用传递需要**有地址**, 而有地址就需要定义。`fwd` 的形参是 `T&&`(引用), 于是触发了对 `MinVals` 的 ODR-use。

**解决**: 提供类外定义, 或先拷贝一份

```cpp
// 方案 A: 类外定义(不要重复初始化)
const std::size_t Widget::MinVals;

// 方案 B: 拷贝后转发
auto copy = std::size_t(Widget::MinVals);
fwd(copy);
```

C++17 起改用 constexpr 静态成员可获得隐含 inline；原来的普通 static const 并未自动变成 inline，ODR-use 时仍需类外定义，或显式使用 inline static const

下面是独立的链接反例：即使使用 C++23，普通 static const 的类内初始化也不补齐这里所需的类外定义。只检查链接失败，不运行。

<!-- cpp-check: std=c++11 expect=fail mode=link diagnostic="NeedsDefinition" -->
```cpp
struct NeedsDefinition { static const int value = 28; };
const int* address() { return &NeedsDefinition::value; }
int main() {
    const int* volatile pointer = address(); // ODR-use 要求成员定义
    return *pointer != 28;
}
```

改用 constexpr 后，C++17 的隐含 inline 使对应程序可链接；C++14 的同一 ODR-use 仍需类外定义。

<!-- cpp-check: std=c++17 reject=c++14 mode=run -->
```cpp
struct DefinedInline { static constexpr int value = 28; };
const int* address() { return &DefinedInline::value; }
int main() {
    const int* volatile pointer = address();
    return *pointer != 28;
}
```

### 情形四: 重载函数名 / 模板名

```cpp
int processVal(int);
int processVal(int, int);

f(processVal);      // ok: f 的形参类型能选出正确的重载
fwd(processVal);    // 错误: 没有类型信息, 无法推导
```

直接调用时编译器知道 `f` 要什么类型, 能据此挑选重载; 但 `fwd` 的形参是 `T&&`, 没有目标类型可供反推。

**解决**: 显式转成确定签名的函数指针

```cpp
using ProcessFuncType = int (*)(int);
ProcessFuncType pf = processVal;
fwd(pf);
```

模板名同理: `fwd(static_cast<ProcessFuncType>(workOnVal))`

### 情形五: 位域

```cpp
struct IPv4Header {
    std::uint32_t totalLength : 16;   // 位域
};

f(h.totalLength);      // ok: 按值传递, 拷贝一份
fwd(h.totalLength);    // 错误: 位域不能绑定非 const 引用
```

原因: 位域可能只占机器字的一部分, 无法取地址, 因此无法绑定引用。而 `T&&` 是引用。

**解决**: 先拷贝出来

```cpp
auto len = static_cast<std::uint16_t>(h.totalLength);
fwd(len);
```

注意: 位域可以绑定 **const 引用**(编译器会先拷贝成临时对象), 但 `fwd` 用的是非 const 的 `T&&`

## 二、统一的理解方式

这五种情形都可以归到两种失败模式:

| 失败模式 | 表现 | 涉及情形 |
| --- | --- | --- |
| **推导不出 T** | 编译错误: 无法推导 | 花括号、重载函数名/模板名 |
| **推导出的 T 不对** | 能编译但行为不同, 或链接失败 | `0`/`NULL`、仅有声明的静态成员、位域 |

第二种更危险, 因为它可能**不报错**。`0` 就是典型: 代码能编译, 但转发出去的是整数而不是指针

## 三、真实案例 - STL 中如何回避这些坑

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/xcharconv_ryu.h`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/xcharconv_ryu.h))

标准库自己写转发代码时, 会刻意避开这些情形。一个典型做法是**在转发前先把参数落成具名变量或明确类型**:

```cpp
// MSVC STL · stl/inc/xcharconv_ryu.h (有删节)
} else if (_Precision < 1'000'000'000) {
```

这行本身与转发无关, 但它所在的算法实现大量使用 `const` 明确的值而非依赖转发推导。库作者的经验是: **只要能用具体类型, 就不要走模板转发** —— 因为转发失败的情形虽少, 一旦踩中, 报错信息离真正原因非常远(多层转发后可能上百行)

反过来, 标准库真正需要完美转发的地方(如 `emplace_back`、`make_shared`)都配了 `static_assert` 或约束来提前给出清晰错误

> 小结: 完美转发的失败情形不多, 但每一类都会让「看起来合理的代码」以难以理解的方式失败. 记住五种情形 + 五种应对, 就能在大部分场景下快速定位

## 四、注意事项

### 花括号是最常见的坑

尤其是「转发参数给容器构造函数」时:

```cpp
template<typename... Ts>
void make_vec(Ts&&... args) {
    std::vector<int> v(std::forward<Ts>(args)...);
}

make_vec({1, 2, 3});   // 错误
```

### nullptr 优于 NULL 优于 0

不只是转发问题。用 `nullptr` 能避免整类重载与推导问题, 见 [nullptr](./12-nullptr.md)

### 重载函数名要显式定型

这是唯一**没有更简洁写法**的情形 —— 必须写一次函数指针类型。可以借 `decltype` 简化:

```cpp
decltype(&processVal) pf = processVal;   // 但重载下 &processVal 仍然有歧义
```

所以通常还是显式写 `int (*)(int)`

### 位域: 用 const 引用也能「转发」

```cpp
auto by_ref = [](const auto& v) { /* ... */ };
by_ref(h.totalLength);   // ok: const 引用可以绑位域
```

因为绑 const 引用时编译器会自动拷贝一份临时对象。但这只适用于「只读」场景

### 多层转发会让错误信息爆炸

`fwd` 转发给另一个模板, 再转发给第三个 —— 每层都增加一段实例化栈。定位技巧: 从报错的**第一行**看起, 那通常是最外层调用

## 五、练习代码

### 练习代码主题

- 0 - [五种失败情形 — 花括号 / 0 与 NULL / 静态 const / 重载函数名 / 位域](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/31-forwarding-failures/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker forwarding-failures
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:完美转发为 C++11
> **后续优化**:
> - **C++17**:`constexpr` 静态成员隐含 `inline`, 改用 constexpr 可避免对应问题；普通 static const 的原规则仍然存在
> - **C++17**:`std::forward` 仍是唯一手段, 但 `if constexpr` 让部分转发逻辑可以绕开模板
> - **C++20**:`requires` 能在转发前就拒绝不合法实参, 给出清晰错误
>
> **教学提示**:本课前置章节是 [完美转发](./20-perfect-forwarding.md) 与 [模板类型推导](./24-template-type-deduction.md)

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
