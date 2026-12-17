<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./44-inspect-types.html
[English]: ../en/cpp11/44-inspect-types.html

# 验证推导结果 - decltype 与 is_same

调试器里两个变量都显示 7，只有一个能修改。C++11 引入的 `decltype` 与 `std::is_same` 可以把对类型的猜测变成编译器检查。对应《Effective Modern C++》条款 1-4、28。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/is_same) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/44-inspect-types.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/44-inspect-types/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

`typeid` 会忽略顶层 cv 限定和引用的差异，`name()` 的格式还依赖实现。要验证库接口是否保留引用，就把预期写进断言。排错时还可以只声明 `template<class> struct Show;`，在局部定义 `Show<decltype(alias)> probe;`，从故意产生的不完整类型诊断中读出实参，然后移除探针。

## 一、基础用法和场景

先分别推导 `T`、形参声明类型和函数体内表达式的值类别。未加括号的名字用声明类型。加括号后，具名形参表达式是左值，哪怕调用端传来临时对象。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <type_traits>

template<class T>
bool inspect(T&& x) {
    using Param = decltype(x);
    using Expr = decltype((x));
    return std::is_same<Param, T&&>::value
        && std::is_same<Expr, T&>::value;
}

bool run_case() {
    const int n = 7;
    auto copy = n;
    auto& alias = n;
    static_assert(std::is_same<decltype(copy), int>::value, "copy");
    static_assert(std::is_same<decltype(alias), const int&>::value, "alias");
    return inspect(n) && inspect(7);
}

int main() { return !run_case(); }
```

**推演结果**

传入 `n` 时 `T = const int&`，两种写法都折叠成 `const int&`。传入 7 时 `T = int`，两列分别为 `int&&` 和 `int&`。把第二处也填成 `T&&` 会只在右值用例失败。

## 二、真实案例 - MSVC STL `<xtr1common>`

[xtr1common · L77-L78](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L77-L78) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty1, class _Ty2>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS is_same : bool_constant<__is_same(_Ty1, _Ty2)> {};
```

这条 Clang 分支把比较交给内建操作，调用者只依赖公开的 `::value`。比较要求类型完全一致，隐式可转换也不能通过。

## 三、注意事项

再试 `const int a[3]{}`。`auto b = a` 得到 `const int*`，`auto& c = a` 保留 `const int (&)[3]`。只验证第一个元素的值无法发现长度信息已经丢失。

## 进阶实验 · 一对括号决定能否写回原对象

表格编辑器需要用同一个函数读取只读记录、修改普通记录。设计要求有两条。普通记录的返回值必须能写回，常量记录的返回值只能读。先手算 `frozen` 这一行，判断哪些类型会随对象的常量性改变。

| 观察点 | 普通记录 | 常量记录 | 推导依据 |
| --- | --- | --- | --- |
| `decltype(row.id)` | `int` | `int` | 未加括号的成员访问取成员声明 |
| `decltype((row.id))` | `int&` | `const int&` | 整个表达式为左值，保留常量性 |
| `auto saved = row.id` | `int` | `int` | 按值保存，复制当前值 |

尾置返回类型可以使用形参名。`T&` 在遇到常量记录时把 `const` 推入 T，同时拒绝将临时记录直接传进来。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <type_traits>
#include <utility>

struct Record { int id; };

template<class T>
auto read_id(T& row) -> decltype((row.id)) {
    return row.id;
}

bool run_case() {
    Record row{7};
    const Record& frozen = row;
    static_assert(std::is_same<decltype(frozen.id), int>::value,
                  "declared member type");
    static_assert(std::is_same<decltype(read_id(frozen)), const int&>::value,
                  "preserve const");
    static_assert(std::is_same<decltype(read_id(row)), int&>::value,
                  "preserve lvalue");
    int backup = read_id(row);
    read_id(row) = 9;
    return &read_id(frozen) == &row.id && backup == 7 && frozen.id == 9;
}

int main() { return !run_case(); }
```

**推演与排错**　`backup` 接收副本，后续写入只会改变原字段。`frozen` 引用同一条记录，所以它看到 9。先去掉返回类型中的外层括号，观察哪条断言首先失败。若只比较初始值 7，错误版本也能读对。地址检查则进一步排除了返回另一个对象引用的实现。

这里刻意没有接受右值。若改为转发引用并返回子对象的引用，调用结束后还要检查外层对象能否继续存活。对照[引用折叠和转发](../templates/09-perfect-forwarding.md)。

## 四、练习代码

- 0 - [分别写出形参、具名表达式和按值副本的类型。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/44-inspect-types/0.cpp)
- 1 - [用返回类型保留可写性，区分成员声明与访问表达式。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/44-inspect-types/1.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp11/tests/44-inspect-types/0.cpp`

```bash
d2x checker cpp11-44-inspect-types-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++17 可用 `std::is_same_v`。需要把类别传给下一级时见[完美转发](./20-perfect-forwarding.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
