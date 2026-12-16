<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./14-detection.html
[English]: ../en/cpp17/14-detection.html

# 检测惯用法 - void_t 与 if constexpr

批量接口把带 `size()` 的值当作集合，其余输入按一项计数。C++17 把 `void_t` 纳入标准库，配合 `if constexpr` 可以把能力检测与使用放在相邻的位置。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/void_t) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/14-detection.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/14-detection/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

只检查名字可能选中一个仅允许修改对象的成员。检测表达式要和实际调用保持一致，包括 `const`、引用以及参数列表。对应条款 27 对模板候选范围的讨论。

## 一、基础用法和场景

从主模板默认参数 `void` 开始。替换偏特化时先形成 `decltype(...)`，合法才映射为 `void` 并匹配。若直接替换失败，回退到 `false_type`。`declval` 出现在不求值语境，不会构造对象。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <type_traits>
#include <utility>
#include <vector>
#include <cstddef>

template<class T, class = void>
struct has_size : std::false_type {};

template<class T>
struct has_size<T, std::void_t<decltype(std::declval<const T&>().size())>>
    : std::true_type {};

struct Mutable { int size() { return 8; } };
struct LvalueOnly {
    std::size_t size() const & { return 4; }
    std::size_t size() const && = delete;
};
struct RvalueOnly {
    std::size_t size() const && { return 7; }
};

template<class T>
std::size_t count(const T& x) {
    if constexpr (has_size<T>::value) return x.size();
    else return 1;
}

bool run_case() {
    static_assert(!has_size<Mutable>::value, "requires const access");
    static_assert(has_size<LvalueOnly>::value, "detect size on const T&");
    static_assert(!has_size<RvalueOnly>::value, "reject rvalue-only size");
    if (count(LvalueOnly{}) != 4 || count(RvalueOnly{}) != 1) return false;
    return count(7) == 1 && count(Mutable{}) == 1
        && count(std::vector<int>{}) == 0
        && count(std::vector<int>{2, 4}) == 2;
}

int main() { return !run_case(); }
```

**验收**　即使传入临时对象，函数体中的 `x` 也是具名的常量左值。`LvalueOnly` 禁用了右值重载，`RvalueOnly` 则只接受右值。两者可以区分 `declval<const T&>()` 和 `declval<const T&&>()`。

**推演结果**

`Mutable` 确实有 `size`，但是常量左值不能调用它。空向量通过检测，运行时计数为 0。换成普通 `if` 后，即使条件恒假，`int` 的成员访问仍需合法。

## 二、真实案例 - MSVC STL `<type_traits>`

[type_traits · L108-L112](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits#L108-L112) （有删节，宏和内部名称沿用仓库快照）。

```cpp
template <class _Ty>
struct _Add_reference<_Ty, void_t<_Ty&>> { // (referenceable type)
    using _Lvalue = _Ty&;
    using _Rvalue = _Ty&&;
};
```

库用相同办法询问 `_Ty&` 能否形成。用 `void` 代入时不能形成引用，偏特化退出，主模板仍然可用。

## 三、注意事项

目前只验证调用合法。若 `size() const` 返回 `void`，会在函数体内产生硬错误。可以让特化继承 `std::is_convertible<decltype(std::declval<const T&>().size()), std::size_t>`，再考虑是否接受负数。

## 四、练习代码

- 0 - [让检测对象和真实形参的 const 属性一致，再选择编译分支。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/14-detection/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp17/tests/14-detection/0.cpp`

```bash
d2x checker cpp17-14-detection-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对照 [C++11 SFINAE](../cpp11/21-sfinae.md)。C++20 的 requires 表达式可直接写出调用要求。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
