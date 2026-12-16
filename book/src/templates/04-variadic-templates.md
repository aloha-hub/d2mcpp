<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./04-variadic-templates.html
[English]: ../en/templates/04-variadic-templates.html

# 可变参数模板 - Variadic templates

一行报表可以来自字符串、向量和定长数组。用 C++11 引入的参数包，一次调用就能按原顺序收集各列长度。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/parameter_pack) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/04-variadic-templates.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/04-variadic-templates/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

每个来源的类型可以不同，返回值却有统一的元素类型。输出数组的长度只取决于实参个数，编译器可以在分配存储前算出它。

## 一、基础用法和场景

`Sources` 是类型包，`sources` 是函数形参包。`sizeof...(Sources)` 数的是类型个数。把省略号放在整个调用表达式之后，就对每个实参各展开一次该调用。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <string>
#include <vector>

template<class... Sources>
std::array<std::size_t, sizeof...(Sources)>
lengths(const Sources&... sources) {
    return {{sources.size()...}};
}

bool run_case() {
    std::string word = "sun";
    std::vector<int> ids{9, 4};
    std::array<int, 0> none{};
    auto sizes = lengths(word, ids, none);
    return sizes.size() == 3 && sizes[0] == 3 && sizes[1] == 2 && sizes[2] == 0
        && lengths().empty() && lengths(ids)[0] == 2;
}

int main() { return !run_case(); }
```

**推演结果**

三个参数展开为 `word.size(), ids.size(), none.size()`，结果依次是 3、2、0。`lengths()` 展开为空列表，返回零长度数组，和传入一个空来源得到的单元素数组有区别。

## 二、真实案例 - MSVC STL `<tuple>`

[tuple · L1172-L1176](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/tuple#L1172-L1176) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class... _Types>
_NODISCARD constexpr tuple<_Unrefwrap_t<_Types>...> make_tuple(_Types&&... _Args) { // make tuple from elements
    using _Ttype = tuple<_Unrefwrap_t<_Types>...>;
    return _Ttype(_STD forward<_Types>(_Args)...);
}
```

`make_tuple` 在返回类型中逐项变换类型，又在构造时把对应的类型与实参一起展开。可先读懂前一处，再观察 `forward` 如何同时使用两个包。

## 三、注意事项

每个来源都要能在常量左值上调用 `size()`，并能列表初始化一个 `std::size_t`。原生数组没有这个成员，试着传入字符串字面量查看失败发生在哪一层。

## 四、练习代码

- 0 - [用参数包长度确定返回类型，在初始化列表中逐项展开 size 调用。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/04-variadic-templates/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/04-variadic-templates/0.cpp`

```bash
d2x checker templates-04-variadic-templates-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++17 的[折叠表达式](../cpp17/05-fold-expressions.md)可以把一包值归约为一个结果。这里保留了每项长度。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
