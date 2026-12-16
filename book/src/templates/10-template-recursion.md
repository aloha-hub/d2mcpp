<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./10-template-recursion.html
[English]: ../en/templates/10-template-recursion.html

# 模板递归拆解数组 - Template recursion

统计原生多维数组中的标量个数，同时找出最内层类型。C++98 的偏特化可以递归拆解数组，本例用 C++11 的 `constexpr` 保存计数。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/remove_all_extents) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/10-template-recursion.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/10-template-recursion/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

`sizeof` 的结果按字节计算。若要知道有多少项以及每项的类型，可以让同一次实例化同时产生类型与常量。

## 一、基础用法和场景

先定义终点，普通元素占一格，原样保留类型。碰到 `T[N]` 就剥去最外层，把余下的 `T` 交给下一次实例化，再乘回这一层的长度。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <type_traits>

template<class T>
struct Shape {
    using scalar = T;
    static constexpr std::size_t cells = 1;
};

template<class T, std::size_t N>
struct Shape<T[N]> {
    using scalar = typename Shape<T>::scalar;
    static constexpr std::size_t cells = N * Shape<T>::cells;
};

bool run_case() {
    using Grid = const short[2][3][4];
    static_assert(std::is_same<Shape<Grid>::scalar, const short>::value, "keep const");
    static_assert(Shape<Grid>::cells == 24, "multiply all dimensions");
    return Shape<int>::cells == 1 && Shape<int[5]>::cells == 5
        && Shape<int*[2]>::cells == 2;
}

int main() { return !run_case(); }
```

**推演结果**

`Grid` 依次剥去 2、3、4，剩余 `const short`。沿相反方向得到 1、4、12、24。指针没有数组界，所以 `int*[2]` 只拆一层。

## 二、真实案例 - MSVC STL `<type_traits>`

[type_traits · L162-L170](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits#L162-L170) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS remove_all_extents { // remove all array extents
    using type = _Ty;
};

template <class _Ty, size_t _Ix>
struct remove_all_extents<_Ty[_Ix]> {
    using type = typename remove_all_extents<_Ty>::type;
};
```

`remove_all_extents` 也把去掉一层界的 `_Ty` 传回模板，直到主模板给出原类型。这里只需要跟踪 `type` 这一条结果。

## 三、注意事项

每一步都必须减小问题。若递归里重新传回 `T[N]`，会依赖尚未完成的实例化。本例仅处理已知界的数组，未知界需要另定规则。

## 四、练习代码

- 0 - [从更低维的 Shape 取得标量类型，并把本层长度乘进总格数。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/10-template-recursion/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/10-template-recursion/0.cpp`

```bash
d2x checker templates-10-template-recursion-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

复习[偏特化](./02-specialization.md)。只有数值随迭代变化时，也可以考虑[常量求值中的循环](./16-compile-time-computation.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
