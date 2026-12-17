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

## 进阶实验 · 重复列中定位第一个匹配项

同一行有两列 `Value`，校正程序只能改第一列。类型列表记录列名，`std::array` 保存实际文本。让编译器根据类型找位置，运行期只需访问对应元素。`sizeof...(Fields)` 把行长和列数绑定在一起。

递归约定很简单。每次查找返回相对于**当前列表**的下标，找不到就返回当前列表的长度。空列表只有缺失这一种结果。首项命中时同样返回 0，当前列表的长度可以区分这两种情况。

| 查找目标 | 递归终点 | 逐层返回的结果 |
| --- | --- | --- |
| `Sensor` | 首项命中 | `0` |
| `Value` | 跳过 `Sensor` 后命中 | `1 + 0` |
| `Unit` | 跳过四列到达空表 | `1 + 1 + 1 + 1 + 0` |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <string>
#include <type_traits>

template<class... Ts> struct Schema {};

template<class Key, class List> struct First;

template<class Key>
struct First<Key, Schema<>> : std::integral_constant<std::size_t, 0> {};

template<class Key, class... Tail>
struct First<Key, Schema<Key, Tail...>>
    : std::integral_constant<std::size_t, 0> {};

template<class Key, class Head, class... Tail>
struct First<Key, Schema<Head, Tail...>>
    : std::integral_constant<std::size_t, 1 + First<Key, Schema<Tail...>>::value> {};

template<class Key, class... Fields>
std::string* lookup(Schema<Fields...>, std::array<std::string, sizeof...(Fields)>& row) {
    constexpr auto i = First<Key, Schema<Fields...>>::value;
    return i < row.size() ? &row[i] : nullptr;
}

struct Sensor;
struct Time;
struct Value;
struct Unit;

bool run_case() {
    using Row = Schema<Sensor, Value, Value, Time>;
    static_assert(First<Sensor, Row>::value == 0, "head");
    static_assert(First<Value, Row>::value == 1, "first occurrence");
    static_assert(First<Time, Row>::value == 3, "last");
    static_assert(First<Unit, Row>::value == 4, "one past the end");
    static_assert(First<Unit, Schema<>>::value == 0, "empty schema");
    std::array<std::string, 4> row{{"A", "5", "6", "noon"}};
    std::array<std::string, 0> empty{};
    auto cell = lookup<Value>(Row{}, row);
    if (cell != &row[1]) return false;
    *cell = "8";
    return row[1] == "8" && row[2] == "6" && !lookup<Unit>(Row{}, row)
        && !lookup<Sensor>(Schema<>{}, empty);
}

int main() { return !run_case(); }
```

**为什么要把 `Key` 写两次？** `First<Key, Schema<Key, Tail...>>` 要求目标与首列类型相同。这条偏特化比任意 `Head` 的规则更具体，命中时无需继续实例化尾部查找。

若误把空表结果写成无符号的 `-1`，递归时加 1 会绕回 0，缺失的列可能指向最后一格。先看 `Unit` 对应的两条断言。再检查 `i < row.size()`，避免给缺失列构造无效的元素引用。成功时返回的指针依赖原行的生命期。

## 四、练习代码

- 0 - [计算列表长度，拼接两个类型包并保留顺序与重复项。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/11-typelist/0.cpp)
- 1 - [递归求首个匹配位置，缺失时返回列数，取地址前检查下标。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/11-typelist/1.cpp)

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
