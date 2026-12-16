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

## 四、练习代码

- 0 - [只对分类类型做退化，并构造正确的标签对象。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/46-tag-dispatch/0.cpp)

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
