<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./11-typelist.html
[English]: ../en/templates/11-typelist.html

# 类型列表与拼接 - Typelist

报表的表头和数据列分别定义，在编译期拼成完整行。C++11 的可变参数模板可把任意多个类型装进一个类型列表。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/parameter_pack) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/11-typelist.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/11-typelist/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

描述列的次序只需要类型名。这里甚至没有定义 `Id`、`Time` 和 `Value` 的对象布局，因此无需为每列构造值。

## 一、基础用法和场景

`Types` 把一个包放进单个类型。`Concat` 的偏特化匹配两个列表，分别推导出 `A...` 和 `B...`，再把两次展开写到同一个实参列表里。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <type_traits>

template<class... Fields>
struct Types {
    static constexpr std::size_t size = sizeof...(Fields);
};

template<class Left, class Right>
struct Concat;

template<class... A, class... B>
struct Concat<Types<A...>, Types<B...>> {
    using type = Types<A..., B...>;
};

struct Id;
struct Value;
struct Time;

bool run_case() {
    using Header = Types<Id, Time>;
    using Payload = Types<Value, Value>;
    using Row = Concat<Header, Payload>::type;
    static_assert(std::is_same<Row, Types<Id, Time, Value, Value>>::value, "keep order");
    static_assert(std::is_same<Concat<Types<>, Row>::type, Row>::value, "left identity");
    static_assert(std::is_same<Concat<Row, Types<>>::type, Row>::value, "right identity");
    return Row::size == 4 && Types<>::size == 0;
}

int main() { return !run_case(); }
```

**推演结果**

左包展开为 `Id, Time`，右包展开为两个 `Value`。顺序和重复项都保留。任意一边换成空列表时，拼接结果与另一边类型完全相同。

## 二、真实案例 - MSVC STL `<variant>`

[variant · L225-L228](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/variant#L225-L228) （有删节，宏和内部名称沿用仓库快照）。

```cpp
template <template <class...> class _List, class... _Items1, class... _Items2>
struct _Meta_concat_<_List<_Items1...>, _List<_Items2...>> {
    using type = _List<_Items1..., _Items2...>;
};
```

`variant` 内部的 `_Meta_concat_` 还把容器模板本身作为参数 `_List`，能用相同规则拼接更多种类的列表。

## 三、注意事项

`Types<A..., Types<B...>>` 会把整个右列表当作一列。此时两个输入各两列，结果却只有三列。检查类型相等比单独数列更能揭示这种错误。

## 四、练习代码

- 0 - [计算列表长度，拼接两个类型包并保留顺序与重复项。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/11-typelist/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/11-typelist/0.cpp`

```bash
d2x checker templates-11-typelist-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

回看[参数包展开](./04-variadic-templates.md)。需要同时保存各列的值时，可对比 [tuple 与 apply](../cpp17/15-apply-invoke.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
