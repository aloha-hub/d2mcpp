<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./15-detection-idiom.html
[English]: ../en/templates/15-detection-idiom.html

# 检测可调用对象的契约 - Detection idiom

过滤器必须能在常量对象上调用，返回严格的 `bool` 且调用不抛异常。C++17 的 `std::void_t` 配合 `if constexpr` 可以分阶段验证这些要求。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/types/void_t) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/15-detection-idiom.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/15-detection-idiom/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

名字存在还不够。返回分数的对象也能接受整数，而一个普通函数即使从不抛出，也可能缺少 `noexcept` 保证。要把这些区别写进测试。

## 一、基础用法和场景

第一步用 `decltype` 形成调用结果类型，合法时 `void_t` 才能让偏特化匹配。第二步在偏特化中判断返回类型和异常规格。最后用 `if constexpr` 让不合格的输入走拒绝分支。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <type_traits>
#include <utility>

template<class T>
using Result = decltype(std::declval<const T&>()(std::declval<int&>()));

template<class T, class = void>
struct SafeFilter : std::false_type {};

template<class T>
struct SafeFilter<T, std::void_t<Result<T>>>
    : std::bool_constant<std::is_same_v<Result<T>, bool>
                      && noexcept(std::declval<const T&>()(std::declval<int&>()))> {};

struct Positive { bool operator()(int n) const noexcept { return n > 0; } };
struct Mutable { bool operator()(int) noexcept { return true; } };
struct Rvalues { bool operator()(int&&) const noexcept { return true; } };
struct Risky { bool operator()(int) const { return false; } };
struct Score { int operator()(int n) const noexcept { return n; } };

template<class T>
bool accepts(const T& filter, int value) noexcept {
    if constexpr (SafeFilter<T>::value) return filter(value);
    else return false;
}

bool run_case() {
    static_assert(SafeFilter<Positive>::value);
    static_assert(!SafeFilter<Mutable>::value && !SafeFilter<int>::value);
    static_assert(!SafeFilter<Rvalues>::value);
    static_assert(!SafeFilter<Risky>::value && !SafeFilter<Score>::value);
    return accepts(Positive{}, 5) && !accepts(Positive{}, -1)
        && !accepts(Score{}, 2) && !accepts(0, 2);
}

int main() { return !run_case(); }
```

**推演结果**

`Mutable` 无法通过常量对象调用，和 `int` 一起留在主模板。`Risky`、`Score` 都进入偏特化，分别在异常规格和返回类型上失败。只有 `Positive` 会真正执行。

## 二、真实案例 - MSVC STL `<xutility>`

[xutility · L1567-L1571](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L1567-L1571) （有删节，宏和内部名称沿用仓库快照）。

```cpp
template <class _Iter, class = void>
constexpr bool _Has_nothrow_unwrapped = false;
template <class _Iter>
constexpr bool _Has_nothrow_unwrapped<_Iter, void_t<decltype(_STD declval<_Iter>()._Unwrapped())>> =
    noexcept(_STD declval<_Iter>()._Unwrapped());
```

`_Has_nothrow_unwrapped` 先用 `void_t` 确认表达式存在，再求 `noexcept`。把第二步移到未经保护的主模板里，缺少成员的类型就会直接报错。

## 三、注意事项

检测表达式的值类别也要与真实调用一致。这里用 `std::declval<int&>()` 模拟函数中具名参数 `value`，避免错误接纳一个只能处理右值的过滤器。

## 四、练习代码

- 0 - [先检测常量过滤器能否接受整数左值，再检查返回类型与异常规格。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/15-detection-idiom/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/15-detection-idiom/0.cpp`

```bash
d2x checker templates-15-detection-idiom-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对比[检测 size 成员](../cpp17/14-detection.md)。C++20 的复合要求可以同时写出表达式、异常约束与返回类型约束。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
