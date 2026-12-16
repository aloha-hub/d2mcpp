<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./05-type-traits.html
[English]: ../en/templates/05-type-traits.html

# 类型萃取与归一化 - Type traits

报表里的类型键需要忽略引用和顶层 cv 限定，同时保留数组长度。C++11 标准化了常用类型萃取，C++14 的 `_t` 别名让多个变换更容易组合。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/remove_cvref) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/05-type-traits.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/05-type-traits/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

`const int&` 和 `int` 表示同一类数值来源。`int[3]` 与 `int*` 却有不同的形状。先写出希望保留的差异，再选择类型变换。

## 一、基础用法和场景

内层 `remove_reference_t` 取出被引用类型，外层 `remove_cv_t` 去掉它的顶层 `const` 与 `volatile`。类型变换给出新类型，谓词 `is_arithmetic` 给出可通过 `value` 读取的布尔结果。

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <type_traits>

template<class T>
using Key = std::remove_cv_t<std::remove_reference_t<T>>;

template<class T>
struct NumericKey : std::is_arithmetic<Key<T>> {};

bool run_case() {
    using Row = const int (&)[3];
    static_assert(std::is_same<Key<Row>, int[3]>::value, "keep extent");
    static_assert(std::is_same<Key<const int* const&>, const int*>::value,
                  "preserve pointee qualifiers");
    static_assert(!std::is_same<Key<Row>, std::decay_t<Row>>::value, "array vs pointer");
    return NumericKey<const long&>::value && NumericKey<volatile double&&>::value
        && !NumericKey<Row>::value && !NumericKey<int*>::value;
}

int main() { return !run_case(); }
```

**推演结果**

`Row` 先变成 `const int[3]`，再变成 `int[3]`。指针用例只移除指针自身的只读限定，所指对象依然只读。两种数值引用都通过算术类型判断。

## 二、真实案例 - MSVC STL `<xtr1common>`

[xtr1common · L241-L246](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L241-L246) （有删节，宏和内部名称沿用仓库快照）。

```cpp
template <class _Ty>
using _Remove_cvref_t _MSVC_KNOWN_SEMANTICS = remove_cv_t<remove_reference_t<_Ty>>;

#if _HAS_CXX20
_EXPORT_STD template <class _Ty>
using remove_cvref_t = _Remove_cvref_t<_Ty>;
```

快照中的 `_Remove_cvref_t` 按相同顺序嵌套两个别名，再通过 C++20 的公共别名向用户开放。

## 三、注意事项

颠倒两步时，`remove_cv_t` 直接作用于引用，无法去掉被引用类型的限定。换成 `decay_t` 则会把数组转成指针。两种修改都能通过部分测试，找出最先失败的断言。

## 四、练习代码

- 0 - [按正确顺序归一化类型，并对结果应用算术类型谓词。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/05-type-traits/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/05-type-traits/0.cpp`

```bash
d2x checker templates-05-type-traits-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++20 加入 `std::remove_cvref_t`。对照[数组推导](./01-template-deduction.md)检查按值传参何时已经丢掉了长度。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
