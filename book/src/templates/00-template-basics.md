<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./00-template-basics.html
[English]: ../en/templates/00-template-basics.html

# 模板基础 - Template basics

一批采样值有两个固定属性，元素类型和样本数。C++98 已支持类模板、函数模板和整数模板实参。这里用 C++11 的 `std::array` 存放样本，连长度为零的批次也能表示。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/templates) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/00-template-basics.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/00-template-basics/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

如果把长度另存为可写字段，它就可能与实际容量不一致。把 `N` 放进类型后，存储和计数算法共享同一个长度。试着预测 `Batch<int, 0>` 能否传给只接受 `Batch<int, 3>` 的函数。

## 一、基础用法和场景

`class T` 声明类型参数，`std::size_t N` 声明编译期的值参数。定义对象时指定二者，调用 `count_zero` 时编译器从形参模式中反推出它们。这里把“零”定义为与 `T{}` 相等的值。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <type_traits>

template<class T, std::size_t N>
struct Batch {
    std::array<T, N> values;
};

template<class T, std::size_t N>
std::size_t count_zero(const Batch<T, N>& batch) {
    std::size_t count = 0;
    for (const auto& value : batch.values) {
        if (value == T{}) ++count;
    }
    return count;
}

bool run_case() {
    Batch<int, 3> a{{{0, 4, 0}}};
    Batch<char, 2> b{{{'0', '1'}}};
    Batch<int, 0> empty{};
    static_assert(!std::is_same<decltype(a), decltype(empty)>::value, "extent matters");
    return count_zero(a) == 2 && count_zero(b) == 0 && count_zero(empty) == 0;
}

int main() { return !run_case(); }
```

**推演结果**

第一个调用实例化 `count_zero<int, 3>`，在下标 0 和 2 处命中。字符 `'0'` 是数字字符，与零初始化的 `char` 不等。空批次不进入循环，计数仍为 0。静态断言验证仅改变长度也会得到不同类型。

## 二、真实案例 - MSVC STL `<array>`

[array · L401-L408](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/array#L401-L408) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty, size_t _Size>
class array { // fixed size array of values
public:
    static_assert(is_object_v<_Ty>, "The C++ Standard forbids containers of non-object types "
                                    "because of [container.requirements].");

    using value_type      = _Ty;
    using size_type       = size_t;
```

`array` 也把类型和元素数量写进模板参数列表。`value_type` 再把选定的元素类型公开给其他泛型代码。

## 三、注意事项

函数体要求 `T{}` 可以构造，且比较结果可以作为条件。自定义类型的默认值未必有数字零的含义。若“缺失值”由用户指定，可把比较目标改成额外的函数参数。

## 四、练习代码

- 0 - [让存储和函数形参共享 T、N，再用元素类型的值初始化结果做比较。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/00-template-basics/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/00-template-basics/0.cpp`

```bash
d2x checker templates-00-template-basics-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

参阅 [C++11 的函数与类模板](../cpp11/19-template-basics.md)。C++17 的[类模板实参推导](../cpp17/04-ctad.md)允许在有合适推导指引等条件下省去类模板实参。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
