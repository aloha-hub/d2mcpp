<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./07-enable-if.html
[English]: ../en/templates/07-enable-if.html

# 限制构造函数 - enable_if

一个序号对象只接受无符号整数，明确排除布尔值。构造函数没有返回类型，本例把 C++11 的 `enable_if` 放进模板形参列表，使用 C++14 的 `enable_if_t` 简写。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/enable_if) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/07-enable-if.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/07-enable-if/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

普通的 `unsigned` 形参允许调用者传负数，再由隐式转换改变它的值。先推导原始类型，再决定构造函数是否可用，就能在调用边界拒绝这类输入。

## 一、基础用法和场景

`enable_if_t<条件, int>` 在条件成立时产生 `int`，成为匿名非类型模板参数的类型。默认实参 0 免去了调用者填写它的需要。条件为假时没有对应的类型，构造函数模板从候选集中退出。

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <type_traits>

struct Sequence {
    unsigned long long value;

    template<class T, std::enable_if_t<
        std::is_unsigned<T>::value && std::is_integral<T>::value
        && !std::is_same<T, bool>::value, int> = 0>
    explicit Sequence(T n) : value(n) {}
};

bool run_case() {
    static_assert(std::is_constructible<Sequence, unsigned>::value, "accept unsigned");
    static_assert(!std::is_constructible<Sequence, int>::value, "reject signed");
    static_assert(!std::is_constructible<Sequence, bool>::value, "reject flags");
    static_assert(!std::is_constructible<Sequence, double>::value, "reject floats");
    Sequence first(0u), next(static_cast<unsigned short>(17));
    return first.value == 0 && next.value == 17;
}

int main() { return !run_case(); }
```

**推演结果**

`0u` 和 `unsigned short` 通过筛选。`bool` 同时满足整数和无符号谓词，需要单独排除。`is_constructible` 允许我们检查本来会导致编译失败的输入。

## 二、真实案例 - MSVC STL `<xtr1common>`

[xtr1common · L49-L58](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xtr1common#L49-L58) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <bool _Test, class _Ty = void>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS enable_if {}; // no member "type" when !_Test

template <class _Ty>
struct enable_if<true, _Ty> { // type is _Ty for _Test
    using type = _Ty;
};

_EXPORT_STD template <bool _Test, class _Ty = void>
using enable_if_t = typename enable_if<_Test, _Ty>::type;
```

主模板没有 `type`。只有第一个参数为 `true` 的偏特化提供该成员，末尾的别名正好访问它。

## 三、注意事项

`explicit` 控制隐式转换，不能单独禁止 `Sequence(-1)` 这样的直接初始化。这里按类型筛选，即使是正的 `int` 也会被拒绝。若要按数值范围判断，应另加值检查。

## 四、练习代码

- 0 - [组合整数和无符号谓词并排除 bool，检查正反两组构造断言。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/07-enable-if/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/07-enable-if/0.cpp`

```bash
d2x checker templates-07-enable-if-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++20 可以用 `requires` 表达同一组约束。要追踪候选为何消失，可回看[表达式替换失败](./06-sfinae.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
