<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./08-tag-dispatch.html
[English]: ../en/templates/08-tag-dispatch.html

# 按迭代器类别分派 - Tag dispatch

给定一对迭代器，数组可直接相减，链表只能逐步前进。C++98 就有迭代器类别标签，本例用 C++11 类型别名把类别交给重载决议。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/iterator/iterator_tags) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/08-tag-dispatch.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/08-tag-dispatch/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

普通运行时分支会要求两段代码都能编译。若算法内包含链表迭代器的减法，程序会在执行之前失败。把两种实现放入独立的函数模板，调用时只实例化所选函数体。

## 一、基础用法和场景

两参数入口从 `iterator_traits` 读取类别，构造空标签作为第三个实参。输入迭代器版本执行计数循环，随机访问版本直接相减。返回值额外记录路径，方便检查。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <iterator>
#include <list>
#include <cstddef>

struct Distance {
    std::ptrdiff_t count;
    bool jumped;
};

template<class It>
Distance measure(It first, It last, std::input_iterator_tag) {
    std::ptrdiff_t n = 0;
    while (first != last) {
        ++first;
        ++n;
    }
    return {n, false};
}

template<class It>
Distance measure(It first, It last, std::random_access_iterator_tag) {
    return {last - first, true};
}

template<class It>
Distance measure(It first, It last) {
    using Tag = typename std::iterator_traits<It>::iterator_category;
    return measure(first, last, Tag{});
}

bool run_case() {
    int a[] = {2, 4, 6};
    std::list<int> b{1, 3};
    auto fast = measure(a, a + 3);
    auto slow = measure(b.begin(), b.end());
    auto empty = measure(b.end(), b.end());
    return fast.jumped && fast.count == 3 && !slow.jumped && slow.count == 2
        && !empty.jumped && empty.count == 0;
}

int main() { return !run_case(); }
```

**推演结果**

指针的随机访问标签精确匹配快速版本。链表的双向标签可以转换为输入标签，因此走循环。空区间连一次递增都没有，距离为 0。

## 二、真实案例 - MSVC STL `<__msvc_iter_core.hpp>`

[__msvc_iter_core.hpp · L46-L54](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/__msvc_iter_core.hpp#L46-L54) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD struct input_iterator_tag {};

_EXPORT_STD struct output_iterator_tag {};

_EXPORT_STD struct forward_iterator_tag : input_iterator_tag {};

_EXPORT_STD struct bidirectional_iterator_tag : forward_iterator_tag {};

_EXPORT_STD struct random_access_iterator_tag : bidirectional_iterator_tag {};
```

沿着继承关系从 `bidirectional_iterator_tag` 经 `forward_iterator_tag` 可以到达 `input_iterator_tag`。反方向不能隐式转换，这正好排除了链表的减法版本。

## 三、注意事项

示例假定同一区间、终点可达、距离能放进 `ptrdiff_t`。通用库通常返回迭代器自身的 `difference_type`。对单遍输入迭代器测距还可能消耗输入。

## 四、练习代码

- 0 - [提取迭代器类别并传入标签对象，补全随机访问路径。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/08-tag-dispatch/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/08-tag-dispatch/0.cpp`

```bash
d2x checker templates-08-tag-dispatch-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

与[布尔标签分派](../cpp11/46-tag-dispatch.md)对照。C++17 的 [if constexpr](../cpp17/01-if-constexpr.md)可以在一个函数体内选择实现。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
