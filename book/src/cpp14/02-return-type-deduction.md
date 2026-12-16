<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./02-return-type-deduction.html
[English]: ../en/cpp14/02-return-type-deduction.html

# 返回类型推导 - return type deduction

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

C++14 允许普通函数把返回类型写成 `auto`, 由编译器从 `return` 语句推导. C++11 只允许在尾置返回类型里用 `-> decltype(...)` 显式给出, 推导这件事只属于 lambda; C++14 把它推广到了所有函数

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/function#Return_type_deduction) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/02-return-type-deduction.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/02-return-type-deduction/0.cpp) |  |

**为什么引入?**

- 函数模板的返回类型经常依赖参数, C++11 里必须写 `-> decltype(...)` 尾置语法, 冗长且容易写错
- lambda 早就支持返回类型推导, 普通函数却不行 —— 同一套语言规则的不一致
- 大量「返回表达式类型一目了然」的小函数, 重复写返回类型是纯噪音

**和尾置返回类型有什么区别?**

- `auto f() -> T` 中的 `auto` 只是**占位符**, 真实类型由 `->` 给出, 编译器**不看函数体**
- `auto f() { return ...; }` 中的 `auto` 是**真推导**, 编译器必须看函数体
- 后果: 后者要求**定义可见**, 不能只在头文件声明、在源文件实现

## 一、基础用法和场景

### 普通函数

```cpp
// C++11 的尾置写法（也可写 int add(...)）
auto add(int a, int b) -> int {
    return a + b;
}

// C++14
auto add(int a, int b) {
    return a + b;      // 推导为 int
}
```

### 所有 return 语句必须推导出同一类型

这是最容易踩的坑: 多个分支返回不同类型时, 编译器不会自动找公共类型, 而是直接报错

<!-- cpp-check: std=c++14 expect=fail diagnostic="deduc|inconsistent|return type" -->
```cpp
auto mixed(bool flag) {
    if (flag) {
        return 1;      // int
    }
    return 2.5;        // double → 与上一条冲突
}
// error: 返回类型推导冲突
```

修法是让所有分支统一类型:

<!-- cpp-check: std=c++14 headers=type_traits mode=run -->
```cpp
auto mixed(bool flag) {
    if (flag) {
        return 1.0;    // 都是 double
    }
    return 2.5;
}
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(mixed(true)), double>::value, "consistent return type");
int main() { return mixed(true) != 1.0 || mixed(false) != 2.5; }
-->

### 函数模板: 省掉尾置语法的啰嗦

C++11 可用尾置语法直接引用参数名来描述返回类型；前置写法也能借助 std::declval 表达相应类型，但较冗长:

```cpp
// C++11
template<typename T1, typename T2>
auto add(const T1& a, const T2& b) -> decltype(a + b) {
    return a + b;
}

// C++14
template<typename T1, typename T2>
auto add(const T1& a, const T2& b) {
    return a + b;
}
```

C++14 的推导能简化许多实现。需要保留结果引用时可用 [decltype(auto)](./01-decltype-auto.md)；需要在签名中参与 SFINAE、显式约定返回类型或分离声明与定义时，尾置返回类型仍适用。

### 递归函数与返回类型推导

递归调用时, 编译器在推导当前函数的返回类型前就需要知道它的返回类型, 所以**递归函数必须至少有一个 return 语句在递归调用之前**让编译器能推出类型:

```cpp
auto factorial(int n) {
    if (n <= 1) {
        return 1;      // 先让编译器看到 int, 之后才能推导递归调用
    }
    return n * factorial(n - 1);
}
```

如果函数体里第一个语句就是递归调用, 推导会失败. 这种情形显式写返回类型更稳妥

## 二、真实案例 - STL 中的返回类型推导

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/chrono`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/chrono));`_NODISCARD` 等为库内部宏, 阅读时可忽略

### 工具函数的返回类型交给编译器

`chrono` 内部有一个构造时区数据库的小工具函数, 返回类型是一长串嵌套模板, 手写既容易出错又毫无信息量:

```cpp
// MSVC STL · stl/inc/chrono (有删节)
template <auto& _Get_tzdb_info, class... _Types>
_NODISCARD auto _Make_unique_tzdb_info(_Types&&... _Args) {
    const auto _Raw_ptr = _Get_tzdb_info(_STD forward<_Types>(_Args)...);

    using _Tzdb_info = remove_pointer_t<decltype(_Raw_ptr)>;

    unique_ptr<_Tzdb_info, _Tzdb_deleter<_Tzdb_info>> _Info{_Raw_ptr};
    // ...
}
```

注意这里还有一个额外好处: 返回类型推导让函数**在内部 `using` 了局部别名**之后仍然能正确工作 —— 手写返回类型时那个 `_Tzdb_info` 别名必须在函数签名之前就可用

> 小结: 返回类型推导省掉的不只是几个字符, 而是「必须在签名处提前知道实现细节」这个约束。这正是它在泛型代码里被大量使用的原因

## 三、注意事项

### 定义必须可见

`auto` 返回类型是真推导, 编译器必须看到函数体。所以**头文件里只放声明是不够的**:

```cpp
// header.h
auto compute(int x);         // 声明: 无法推导, 编译器不知道返回类型

// 调用方
auto r = compute(1);         // error: 使用前必须看到定义
```

而 `auto f() -> int` 这种尾置写法不受此限, 因为类型在签名里就写清楚了

### 虚函数不能使用需要推导的返回类型

C++14/17/20/23 都不允许 `virtual auto f() { return 1; }`。`virtual auto f() -> int;` 则合法，因为返回类型已显式指定。不要将尾置占位符与函数体返回类型推导混为一谈。

### 与 lambda 的隐式推导同源

lambda 的返回类型推导规则和普通函数一致 —— 都是「从 return 语句推」。理解前者就理解了后者, 反过来也成立

### 不要为了省字而滥用

返回类型复杂的函数用推导会降低可读性: 调用方看签名时看不到返回类型, 必须跳到实现处。经验法则:

- 返回类型简单明确(int / string / 容器)→ 显式写出更好读
- 返回类型是长模板嵌套、且实现只有一两条 return → 用 `auto` 更清爽

## 四、练习代码

### 练习代码主题

- 0 - [auto 返回类型推导 — 统一返回类型 / 推导结果确认](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/02-return-type-deduction/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker return-type-deduction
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
