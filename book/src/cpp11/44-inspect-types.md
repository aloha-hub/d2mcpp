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

## 四、练习代码

- 0 - [分别写出形参、具名表达式和按值副本的类型。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/44-inspect-types/0.cpp)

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
