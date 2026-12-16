<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./16-compile-time-computation.html
[English]: ../en/templates/16-compile-time-computation.html

# 编译期计算列偏移 - Compile-time computation

定宽记录的每一列从哪里开始？C++14 允许在 `constexpr` 函数中写循环，C++17 让我们可以在常量求值中用 `std::array` 的可写下标构造整张偏移表。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/constexpr) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/16-compile-time-computation.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/16-compile-time-computation/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

给出各列宽度，第一列从 0 开始，每一列的结束位置也是下一列的起点。额外保存最后一列的终点，就可以直接取得记录总宽。

## 一、基础用法和场景

先把宽度包展开成数组，再从头累加。第 `i` 列占用半开区间 `[result[i], result[i + 1])`。宽度上限和列数上限确保本例的总宽不超过 6400。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <array>
#include <cstddef>

template<std::size_t... Widths>
constexpr auto offsets() {
    constexpr std::size_t n = sizeof...(Widths);
    static_assert(n <= 32 && ((Widths <= 200) && ...), "report limits");
    std::array<std::size_t, n> widths{Widths...};
    std::array<std::size_t, n + 1> result{};
    for (std::size_t i = 0; i < n; ++i)
        result[i + 1] = result[i] + widths[i];
    return result;
}

bool run_case() {
    constexpr auto at = offsets<3, 0, 2, 4>();
    static_assert(at[0] == 0 && at[1] == 3 && at[2] == 3);
    static_assert(at[3] == 5 && at[4] == 9);
    constexpr auto none = offsets<>();
    static_assert(none.size() == 1 && none[0] == 0);
    std::array<char, at.back()> row{};
    return row.size() == 9 && offsets<200>().back() == 200;
}

int main() { return !run_case(); }
```

**推演结果**

宽度 3、0、2、4 产生边界 0、3、3、5、9。相同的相邻边界表示空列。没有任何列时仍然保留起点 0。用末项作为数组长度，要求编译器在编译期得到这个值。

## 二、真实案例 - MSVC STL `<__msvc_iter_core.hpp>`

[__msvc_iter_core.hpp · L513-L522](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/__msvc_iter_core.hpp#L513-L522) （有删节，宏和内部名称沿用仓库快照）。

```cpp
constexpr size_t _Meta_find_index_i_(const bool* const _Ptr, const size_t _Count, size_t _Idx = 0) {
    // return the index of the first true in the _Count bools at _Ptr, or _Meta_npos if all are false
    for (; _Idx < _Count; ++_Idx) {
        if (_Ptr[_Idx]) {
            return _Idx;
        }
    }

    return _Meta_npos;
}
```

库里的元函数也使用普通循环扫描布尔数组。它返回第一个真值的下标，我们则保留每一步累加的结果。两种算法都无需按下标递归实例化新类型。

## 三、注意事项

`constexpr` 函数本身仍可能在运行期调用。这里的 `constexpr` 变量初始化和数组模板实参要求常量表达式。试把结果数组长度改成 `n`，检查最后一次写入的位置。

## 四、练习代码

- 0 - [为起点和所有终点分配空间，按列宽计算前缀和。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/16-compile-time-computation/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/16-compile-time-computation/0.cpp`

```bash
d2x checker templates-16-compile-time-computation-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

回看 [C++14 的 constexpr 循环](../cpp14/06-relaxed-constexpr.md)与 [C++17 折叠表达式](../cpp17/05-fold-expressions.md)。下一节用总宽构造报表。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
