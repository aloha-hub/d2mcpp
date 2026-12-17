<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./01-template-deduction.html
[English]: ../en/templates/01-template-deduction.html

# 从数组推导类型与长度 - Template argument deduction

采样器给出一个原生数组。如何只传一个参数，就能找到末项并保留它的可写性？C++98 的数组引用推导能同时获取元素类型和长度，本例用 C++11 的 `decltype` 检查结果。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/template_argument_deduction) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/01-template-deduction.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/01-template-deduction/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

在函数形参中，`T samples[N]` 会调整为指针类型，长度随之丢失。引用可以直接绑定数组，因而让 `N` 参与推导。

## 一、基础用法和场景

从名字向外读 `T (&samples)[N]`。`samples` 先与 `&` 结合，引用一个长度为 `N` 的数组，元素类型为 `T`。返回类型 `T&` 让调用者访问原元素。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <type_traits>

template<class T, std::size_t N>
T& last_sample(T (&samples)[N]) {
    return samples[N - 1];
}

bool run_case() {
    int row[] = {4, 7, 9};
    const short one[] = {8};
    static_assert(std::is_same<decltype(last_sample(one)), const short&>::value,
                  "preserve read-only access");
    last_sample(row) = 5;
    return row[0] == 4 && row[2] == 5 && last_sample(one) == 8
        && last_sample("abc") == '\0';
}

int main() { return !run_case(); }
```

**推演结果**

`row` 推出 `T = int` 和 `N = 3`，赋值改写下标 2。`one` 推出 `T = const short` 和 `N = 1`，结果只能读取。字符串字面量 `"abc"` 的长度为 4，末项是结束字符。

## 二、真实案例 - MSVC STL `<xutility>`

[xutility · L2301-L2304](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L2301-L2304) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty, size_t _Size>
_NODISCARD constexpr size_t size(const _Ty (&)[_Size]) noexcept {
    return _Size;
}
```

`std::size` 的数组重载也用括号固定引用声明，并直接返回推导出的 `_Size`。它只观察长度，因此使用只读引用。

## 三、注意事项

标准原生数组的界必须大于零。指针无法提供这个界，不能传给此函数。移除返回类型上的 `&` 再编译，观察赋值表达式与静态断言各自的诊断。

## 进阶实验 · 只让采样行决定类型

采样器把读数存成 `short`，调用者习惯用 `-1` 表示缺测。若第三个形参直接写成 `T fallback`，编译器从第一项推出 `short`，又从 `-1` 推出 `int`。两次推导发生冲突，即使这个数完全放得进 `short`，调用也无法成立。

C++11 中可以自己写一个保留原类型的 `Identity`。在 `typename Identity<T>::type` 中，`::` 左侧属于**非推导语境**。这个位置只使用其他形参已经确定的 `T`。`typename` 告诉编译器接下来要用的是类型。

| 调用中的行和后备值 | 第一项推出的 `T, N` | 确定形参类型后发生的转换 |
| --- | --- | --- |
| `levels, -1` | `short, 2` | `int` 转成 `short` |
| `labels, "?"` | `std::string, 1` | 字符串字面量用于构造字符串 |
| `none, 9` | `short, 0` | `9` 转成 `short`，没有可读元素 |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <string>
#include <type_traits>

template<class T>
struct Identity { using type = T; };

template<class T, std::size_t N>
T sample_or(const std::array<T, N>& row, std::size_t i,
            typename Identity<T>::type fallback) {
    return i < N ? row[i] : fallback;
}

bool run_case() {
    const std::array<short, 2> levels{{4, 8}};
    std::array<std::string, 1> labels{{"live"}};
    std::array<short, 0> none{};
    static_assert(std::is_same<decltype(sample_or(levels, 1, -1)), short>::value,
                  "the row determines the type");
    static_assert(std::is_same<decltype(sample_or(labels, 1, "?")),
                               std::string>::value, "return an owned string");
    return sample_or(levels, 1, -1) == 8 && sample_or(levels, 2, -1) == -1
        && sample_or(none, 0, 9) == 9 && sample_or(labels, 0, "?") == "live"
        && sample_or(labels, 1, "?") == "?";
}

int main() { return !run_case(); }
```

**排查推导冲突。** 将第三个形参改回 `T`，先读编译器列出的两个候选类型。临时写成 `sample_or<short>(levels, 1, -1)` 可以固定 `T`，验证问题出在推导阶段。再把模板恢复为上面的形式，让调用者省去显式类型。

这里按值返回，避免把局部后备值的引用带出函数。代价是即便下标有效，进入函数前也要初始化 `fallback`。非推导语境依然允许普通隐式转换，数值超出范围时需要另作检查。

## 四、练习代码

- 0 - [用数组引用保留长度，返回从零开始编号的最后一个元素。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/01-template-deduction/0.cpp)
- 1 - [用非推导语境接收后备值，越界时按元素类型返回它。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/01-template-deduction/1.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/01-template-deduction/0.cpp`

```bash
d2x checker templates-01-template-deduction-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对比 [C++11 的三类形参推导](../cpp11/24-template-type-deduction.md)。C++17 可用 `std::size` 统一查询数组和容器长度。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
