<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./02-tuple.html
[English]: ../en/projects/02-tuple.html

# 手写 Tuple - 按索引访问与引用保留

C++11 的可变参数模板能存储任意个类型。本项目用 C++17 的 `if constexpr` 实现按索引访问的值元组，利用 `decltype(auto)` 保留元素的引用和常量限定。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/tuple) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/02-tuple.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/02-tuple/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

一条记录有两个整数和一份独占资源。按类型取整数会遇到歧义，按索引取则有唯一答案。写入第一列必须修改原记录，取走最后一列也不能复制资源。

## 一、基础用法和场景

**展开布局。** `Tuple<int, int, P>` 存一份 `int` 和一个 `Tuple<int, P>`，最深处是 `Tuple<>`。`pack` 负责衰变后按值保存。构造函数每层按值接收，方便观察每个参数进入哪一层。

**逐层下降。** 对 `at<2>`，两次选择 `tail` 后取 `head`。每一步都转发当前元组，遇到索引 0 后编译器丢弃递归分支。尝试删去返回 `head` 时的圆括号，先预测哪个断言会失败。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

template<class... T> struct Tuple;

template<> struct Tuple<> {
    static constexpr std::size_t size = 0;
};

template<class Head, class... Tail>
struct Tuple<Head, Tail...> {
    static constexpr std::size_t size = 1 + sizeof...(Tail);
    Head head;
    Tuple<Tail...> tail;

    explicit Tuple(Head first, Tail... rest)
        : head(std::move(first)), tail(std::move(rest)...) {}
};

template<std::size_t I, class T>
decltype(auto) at(T&& t) {
    static_assert(I < std::decay_t<T>::size, "index out of bounds");
    if constexpr (I == 0)
        return (std::forward<T>(t).head);
    else
        return at<I - 1>(std::forward<T>(t).tail);
}

template<class... A>
auto pack(A&&... a) {
    return Tuple<std::decay_t<A>...>(std::forward<A>(a)...);
}

bool run_case() {
    auto empty = pack();
    static_assert(decltype(empty)::size == 0);
    int n = 5;
    auto row = pack(n, 6, std::make_unique<int>(7));
    const auto& view = row;
    static_assert(decltype(row)::size == 3);
    static_assert(std::is_same_v<decltype(at<1>(row)), int&>);
    static_assert(std::is_same_v<decltype(at<1>(view)), const int&>);
    static_assert(std::is_same_v<decltype(at<1>(std::move(row))), int&&>);
    static_assert(std::is_same_v<decltype(at<1>(std::move(view))), const int&&>);
    at<0>(row) = 10;
    auto owner = at<2>(std::move(row));
    return n == 5 && at<0>(view) == 10 && at<1>(row) == 6
        && owner && *owner == 7 && !at<2>(row);
}

int main() { return !run_case(); }
```

**推演结果**

`decltype` 对无括号成员访问取声明类型，加括号后按表达式的值类别推导。四个断言分别检查可写、只读、右值和常量右值。修改首列不影响 `n`，移动末列只清空原记录里的指针。

## 二、真实案例 - MSVC STL `<tuple>`

[tuple · L1079-L1089](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/tuple#L1079-L1089) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <size_t _Index, class... _Types>
_NODISCARD constexpr tuple_element_t<_Index, tuple<_Types...>>& get(tuple<_Types...>& _Tuple) noexcept {
    using _Ttype = typename tuple_element<_Index, tuple<_Types...>>::_Ttype;
    return static_cast<_Ttype&>(_Tuple)._Myfirst._Val;
}

_EXPORT_STD template <size_t _Index, class... _Types>
_NODISCARD constexpr const tuple_element_t<_Index, tuple<_Types...>>& get(const tuple<_Types...>& _Tuple) noexcept {
    using _Ttype = typename tuple_element<_Index, tuple<_Types...>>::_Ttype;
    return static_cast<const _Ttype&>(_Tuple)._Myfirst._Val;
}
```

MSVC STL 通过 `tuple_element` 定位存储层，再用两个重载区分左值的常量性。我们的递归函数在每层使用转发保留这一区别。

## 三、注意事项

索引必须是编译期常量。不要保存临时元组里元素的引用。按值递归构造会重复移动尾部参数，元素很多时移动次数为平方量级。`decay_t` 会把数组变成指针，元组不会延长数组生命。

## 四、练习代码

- 0 - [展开尾参数包，转发元组和工厂参数，保留成员引用。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/02-tuple/0.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/02-tuple/0.cpp`

```bash
d2x checker projects-02-tuple-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

回看[可变参数模板](../cpp11/15-variadic-templates.md)和 [if constexpr](../cpp17/01-if-constexpr.md)。扩展题是用 `index_sequence` 写一个 `apply`，让它也能处理空元组。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
