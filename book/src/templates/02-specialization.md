<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./02-specialization.html
[English]: ../en/templates/02-specialization.html

# 全特化与偏特化 - Specialization

报表把标量映射到一列，数组映射到多列，但约定 `char[4]` 表示单个标识符。用 C++98 已支持的类模板特化表达这三条规则。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/partial_specialization) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/02-specialization.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/02-specialization/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

普通类型只需要一个默认值。数组需要从类型中拆出长度，固定格式的标识符又有自己的解释。分别写出可匹配的类型模式，读者就能看清每条规则的适用范围。

## 一、基础用法和场景

先写主模板，再用 `T[N]` 偏特化已知界数组。此时元素类型和长度仍然可变。全特化以 `template<>` 开头，所有参数都已确定。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>

template<class T>
struct Columns { static constexpr std::size_t count = 1; };

template<class T, std::size_t N>
struct Columns<T[N]> { static constexpr std::size_t count = N; };

template<>
struct Columns<char[4]> { static constexpr std::size_t count = 1; };

bool run_case() {
    static_assert(Columns<int[4]>::count == 4, "four independent samples");
    static_assert(Columns<char[4]>::count == 1, "one identifier");
    return Columns<int>::count == 1 && Columns<char[3]>::count == 3
        && Columns<const char[4]>::count == 4;
}

int main() { return !run_case(); }
```

**推演结果**

`int[4]` 与 `char[3]` 匹配数组模式，各自得到 4 和 3。精确的 `char[4]` 使用全特化。`const char[4]` 仍匹配数组模式，推导出的 `T` 是 `const char`。

## 二、真实案例 - MSVC STL `<type_traits>`

[type_traits · L144-L157](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits#L144-L157) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS remove_extent { // remove array extent
    using type = _Ty;
};

template <class _Ty, size_t _Ix>
struct remove_extent<_Ty[_Ix]> {
    using type = _Ty;
};

template <class _Ty>
struct remove_extent<_Ty[]> {
    using type = _Ty;
};
```

`remove_extent` 的主模板保持输入类型。两处偏特化分别匹配已知界和未知界数组，各剥掉最外面的一层。

## 三、注意事项

全特化需要在会导致隐式实例化的首次使用之前声明。函数模板不支持偏特化，要按实参形状改变函数行为时可以考虑重载。

## 四、练习代码

- 0 - [拆出数组长度，再把四元素 char 数组单独映射到一列。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/02-specialization/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/02-specialization/0.cpp`

```bash
d2x checker templates-02-specialization-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++14 的[变量模板](../cpp14/04-variable-templates.md)也支持偏特化。下一节会在模板内部引用另一个模板的结果。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
