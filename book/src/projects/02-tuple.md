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

## 进阶实验 · 什么时候能按类型取一列？

`Tuple<int, int, P>` 可以按类型取出唯一的指针。取 `int` 时即使找到第一个匹配项，也不能断定这一列就是调用者想要的。我们让重载只在恰好匹配一次时参与候选，保留按索引访问作为重复类型的选择。

### 分开处理声明类型与表达式类型

1. 简化为聚合元组，沿用 `head/tail` 布局。对声明的元素类型逐个做 `is_same`，加法折叠从 0 开始，空元组也得到合法结果。重复、缺失分别得到 2 和 0。
2. 用 `decay_t<Row>` 去掉元组外层的引用和常量限定，供 `Matches` 匹配。元素类型本身仍须精确相同。`decltype(row.head)` 不加括号，读取成员声明的类型。
3. 真正返回成员时要加括号，让 `decltype(auto)` 根据表达式推导引用。每次递归都要转发，因为具名的 `row` 在函数体内是左值。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

template<class... T> struct Tuple;
template<> struct Tuple<> {};
template<class H, class... T> struct Tuple<H, T...> {
    H head;
    Tuple<T...> tail;
};

template<class Key, class Row> struct Matches;
template<class Key, class... T>
struct Matches<Key, Tuple<T...>> {
    static constexpr std::size_t count =
        (std::size_t{0} + ... + std::is_same_v<Key, T>);
};

template<class Key, class Row,
         std::enable_if_t<Matches<Key, std::decay_t<Row>>::count == 1, int> = 0>
decltype(auto) column(Row&& row) {
    if constexpr (std::is_same_v<Key, decltype(row.head)>)
        return (std::forward<Row>(row).head);
    else
        return column<Key>(std::forward<Row>(row).tail);
}

// Detect whether overload resolution can form column<Key>(row).
template<class Key, class Row, class = void>
struct HasColumn : std::false_type {};
template<class Key, class Row>
struct HasColumn<Key, Row, std::void_t<decltype(column<Key>(std::declval<Row>()))>>
    : std::true_type {};

bool run_case() {
    using P = std::unique_ptr<int>;
    using Row = Tuple<int, int, P>;
    static_assert(!HasColumn<int, Tuple<>&>::value);
    static_assert(!HasColumn<int, Row&>::value);
    static_assert(!HasColumn<long, Row&>::value);
    static_assert(HasColumn<P, Row&>::value);
    Row row{1, {2, {std::make_unique<int>(3), {}}}};
    const auto& view = row;
    static_assert(std::is_same_v<decltype(column<P>(view)), const P&>);
    static_assert(std::is_same_v<decltype(column<P>(std::move(row))), P&&>);
    auto& slot = column<P>(row);
    if (!slot) return false;
    *slot = 9;
    auto owner = column<P>(std::move(row));
    return owner && *owner == 9 && !slot && row.head == 1 && row.tail.head == 2;
}

int main() { return !run_case(); }
```

**怎样测试不能编译的调用？** `HasColumn` 把调用放在 `void_t` 的替换位置。约束失败时找不到可用重载，偏特化被舍弃，主模板给出 `false`。若只在函数体里写 `static_assert`，检测时实例化函数体可能直接报错，失去这个布尔结果。

把 `std::move(row)` 写进 `decltype` 不会移动任何对象。执行最后一次初始化时，移动构造才把指针交给 `owner`。此前取得的 `slot` 仍绑定在原来的第三列，所以它现在为空。这里传入的具名元组一直存活，切勿把临时元组的成员引用留到下一条语句使用。

## 四、练习代码

- 0 - [展开尾参数包，转发元组和工厂参数，保留成员引用。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/02-tuple/0.cpp)
- 1 - [统计类型出现次数，约束重载并沿递归路径保留元素引用。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/02-tuple/1.cpp)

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
