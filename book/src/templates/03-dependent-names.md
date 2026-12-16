<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./03-dependent-names.html
[English]: ../en/templates/03-dependent-names.html

# 依赖名的消歧 - Dependent names

缓存通过模板参数选择存储方式。如何声明一个类型由存储策略决定的成员？本例结合 C++98 的依赖名规则和 C++11 的别名模板。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/dependent_name) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/03-dependent-names.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/03-dependent-names/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

编译器解析 `Cache` 时还不知道 `S` 是什么。`Block` 可能是普通名字，紧跟的 `<` 可能是小于号。依赖基类中的名字也不会自动参加定义时的普通非限定查找。

## 一、基础用法和场景

显式写 `S::` 指定查找范围。`template` 说明后面是带模板实参的名字，`typename` 说明整个限定名表示类型。把 `Storage<long>` 和 2 代入后，成员声明等价于 `std::array<long, 2> slots{}`。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <type_traits>

template<class T>
struct Storage {
    template<std::size_t N>
    using Block = std::array<T, N>;
};

template<class S, std::size_t N>
struct Cache : S {
    typename S::template Block<N> slots{};
};

bool run_case() {
    Cache<Storage<long>, 2> a;
    Cache<Storage<char>, 0> b;
    static_assert(std::is_same<decltype(a.slots), std::array<long, 2>>::value,
                  "use the storage policy");
    a.slots[1] = 9;
    return a.slots[0] == 0 && a.slots[1] == 9 && b.slots.empty();
}

int main() { return !run_case(); }
```

**推演结果**

`slots{}` 将两个数初始化为零。第二项写入 9，第一项保持原值。另一个实例把别名中的元素换成 `char`、长度换成 0，仍能调用 `empty()`。

## 二、真实案例 - MSVC STL `<functional>`

[functional · L1234-L1239](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/functional#L1234-L1239) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    template <class _Fx, typename _Mybase::template _Enable_if_callable_t<_Fx, function> = 0>
    function(_Fx&& _Func) {
        static_assert(is_copy_constructible_v<decay_t<_Fx>>,
            "The target function object type must be copy constructible (N4988 [func.wrap.func.con]/10.1).");
        this->_Reset(_STD forward<_Fx>(_Func));
    }
```

`function` 的构造函数也从依赖基类 `_Mybase` 选取别名模板。先找到 `template` 后的名字，再把 `typename` 后的整体读作一个类型。

## 三、注意事项

C++20 在某些只可能出现类型的位置允许省去 `typename`。本例保留显式写法，以兼容早期标准。关键词只帮助解析，无法为缺少 `Block` 的策略补上定义。

## 四、练习代码

- 0 - [在限定名中分别标明成员模板和最终的类型。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/03-dependent-names/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/03-dependent-names/0.cpp`

```bash
d2x checker templates-03-dependent-names-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对比 [C++11 的成员函数模板调用](../cpp11/45-dependent-names.md)和[别名模板](../cpp11/14-type-alias.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
