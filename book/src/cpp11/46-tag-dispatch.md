<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./46-tag-dispatch.html
[English]: ../en/cpp11/46-tag-dispatch.html

# 标签分发 - tag dispatch

调用方既能传编号又能传名称。C++11 的类型萃取与转发引用让我们保留一个入口，按参数类型选择实现。对应条款 26-28。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/is_integral) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/46-tag-dispatch.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/46-tag-dispatch/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

如果把 `lookup(int)` 和 `lookup(T&&)` 放在一起，`short` 到 `int` 要提升，模板却能精确匹配。需要先确定参数属于哪一类，再让这一类内部的转换参与选择。

## 一、基础用法和场景

把工作分成三步。对类型副本去引用、去顶层限定并做退化，对结果取整数标签，最后把原实参和空标签对象一起传递。标签的类型参与重载选择。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <string>
#include <type_traits>
#include <utility>

int resolve(int id, std::true_type) { return id; }
int resolve(const std::string& s, std::false_type) {
    return s == "blue" ? 7 : -1;
}

template<class T>
int lookup(T&& x) {
    using Plain = typename std::decay<T>::type;
    using Tag = typename std::is_integral<Plain>::type;
    return resolve(std::forward<T>(x), Tag{});
}

bool run_case() {
    const short id = 3;
    return lookup(id) == 3 && lookup(9) == 9
        && lookup("blue") == 7 && lookup(std::string("red")) == -1;
}

int main() { return !run_case(); }
```

**推演结果**

`id` 使 `T` 推导为 `const short&`。直接问这个引用是否为整数会得到假。退化后得到 `short`，走编号重载。字符串字面量退化得到指针，走名称重载并构造字符串。

## 二、真实案例 - MSVC STL `<xtr1common>`

[xtr1common · L46-L47](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L46-L47) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD using true_type  = bool_constant<true>;
_EXPORT_STD using false_type = bool_constant<false>;
```

两个别名对应不同的类模板实例。把它们换成同一个 `bool` 后，两个形参列表就不能再靠标签类型区分。

## 三、注意事项

`bool` 和字符也是整数类型，大整数也可能超出 `int` 范围。本例只接受可表示的编号和有效名称。扩展到外部输入时先约束允许的类型并校验范围。若希望不合规调用退出候选集，使用 [SFINAE](./21-sfinae.md)。

## 进阶实验 · 两个长度都对，哪个实现多走了三步

一段日志切片可以是连续数组，也可以是单向链表。两种输入都给出半开区间。若只测长度，把全部迭代器逐个向前挪也能过关。我们同时记录显式执行 `++first` 的次数，把选错路径变成可观察的结果。

1. 先通过 `iterator_traits` 获取类别，避免假定迭代器是带嵌套别名的类。原生指针也能参加。
2. `forward_iterator_tag` 可以转换到输入迭代器标签，单向链表走逐步计数的重载。
3. 随机访问标签与第二个重载精确匹配。两个端点相减取得距离，无需访问元素。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <iterator>
#include <forward_list>
#include <vector>
#include <cstddef>
#include <type_traits>

struct Cost { std::ptrdiff_t length; int increments; };

template<class It>
Cost measure(It first, It last, std::input_iterator_tag) {
    Cost c{0, 0};
    for (; first != last; ++first) { ++c.length; ++c.increments; }
    return c;
}

template<class It>
Cost measure(It first, It last, std::random_access_iterator_tag) {
    return {last - first, 0};
}

template<class It>
Cost distance_cost(It first, It last) {
    using Category = typename std::iterator_traits<It>::iterator_category;
    return measure(first, last, Category{});
}

bool run_case() {
    const std::vector<int> v{2, 3, 5};
    const std::forward_list<int> f{2, 3, 5};
    auto a = distance_cost(v.begin(), v.end());
    auto b = distance_cost(f.begin(), f.end());
    auto c = distance_cost(f.end(), f.end());
    int raw[] = {3, 4};
    auto d = distance_cost(raw, raw + 2);
    return a.length == 3 && a.increments == 0
        && b.length == 3 && b.increments == 3
        && c.length == 0 && c.increments == 0
        && d.length == 2 && d.increments == 0;
}

int main() { return !run_case(); }
```

**手算一次**　向量得到 `{3, 0}`，链表得到 `{3, 3}`，空链表区间得到 `{0, 0}`。将派发处统一填成 `std::input_iterator_tag{}`，三个长度依旧正确，向量步数会暴露退化。

计数器是教学探针，记录显式步进次数，不能换算成耗时。调用者须保证同一区间中从 first 可到达 last，计数也必须落在本例可表示范围内。实际项目优先考虑 `std::distance`。

## 四、练习代码

- 0 - [只对分类类型做退化，并构造正确的标签对象。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/46-tag-dispatch/0.cpp)
- 1 - [通过迭代器类别选择测距路径，同时检验结果与步进次数。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/46-tag-dispatch/1.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp11/tests/46-tag-dispatch/0.cpp`

```bash
d2x checker cpp11-46-tag-dispatch-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++14 可写 `decay_t<T>`。C++17 可在同一模板用 [if constexpr](../cpp17/01-if-constexpr.md) 丢弃不适用的分支。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
