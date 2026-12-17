<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./14-expression-templates.html
[English]: ../en/templates/14-expression-templates.html

# 延迟计算列之和 - Expression templates

三列数据相加，调用者只想读一行。表达式模板用嵌套类型记录操作，等到访问元素时才执行。这个模式可用早期 C++ 模板实现，这里用 C++14 推导工厂返回类型。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/auto) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/14-expression-templates.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/14-expression-templates/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

逐步生成中间数组会计算所有行。把子表达式保存为对象，可以只沿指定下标访问输入。读取计数器让求值时机可以直接观察。

## 一、基础用法和场景

叶子 `Column` 借用数组和计数器。`Sum<L, R>` 按值保存子节点，索引时才向两侧请求同一行。第二次组合得到 `Sum<Sum<Column, Column>, Column>`。

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <array>
#include <cstddef>

struct Column {
    const std::array<int, 2>& values;
    int& reads;
    int operator[](std::size_t i) const {
        ++reads;
        return values[i];
    }
};

template<class L, class R>
struct Sum {
    L left;
    R right;
    int operator[](std::size_t i) const {
        return left[i] + right[i];
    }
};

template<class L, class R>
auto plus_columns(L a, R b) {
    return Sum<L, R>{a, b};
}

bool run_case() {
    int reads = 0;
    std::array<int, 2> a{{1, 4}}, b{{2, 5}}, c{{3, 6}};
    auto ab = plus_columns(Column{a, reads}, Column{b, reads});
    auto expr = plus_columns(ab, Column{c, reads});
    if (reads != 0 || expr[1] != 15 || reads != 3) return false;
    a[0] = 10;
    return expr[0] == 15 && reads == 6;
}

int main() { return !run_case(); }
```

**推演结果**

构造后读取次数仍是 0。下标 1 触发三次读取，结果是 4 + 5 + 6。随后修改第一列，下标 0 读到新值 10，得到 10 + 2 + 3。计数器累计为 6。

## 二、真实案例 - MSVC STL `<ranges>`

[ranges · L7752-L7756](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/ranges#L7752-L7756) （有删节，宏和内部名称沿用仓库快照）。

```cpp
        private:
            _NODISCARD constexpr auto _Dereference_closure() const noexcept {
                return [this](const auto&... _Itrs) noexcept(noexcept(_STD invoke(*_Parent->_Function,
                           *_Itrs...))) -> decltype(auto) { return _STD invoke(*_Parent->_Function, *_Itrs...); };
            }
```

`zip_transform_view` 的解引用辅助函数也在访问时取得各输入的当前元素，再交给函数对象。这里对照的是按需计算的方式，标准视图采用迭代器接口。

## 三、注意事项

节点复制的只是轻量描述，数组和计数器必须活到最后一次读取。只访问有效下标，并确保加法结果能用 `int` 表示。若多次读取同一行，表达式会重复计算，适合先缓存结果。

## 进阶实验 · 倒序写回时保护尚未读取的元素

数据源按时间升序存放，导出时要把最新读数放在前面。`Reversed<E>` 只改变下标映射，节点按值保存 `E`，最底层的 `Samples<N>` 仍然借用原数组。如果目标和输入恰好是同一个数组，这两条访问路径就形成了别名。

先假设直接执行 `out[i] = expr[i]`。当输入是 `{7, 2, 3}` 时，追踪每一步会看到问题出在哪里。

| 目标下标 | 源下标 | 直接写回后的数组 | 只写临时数组时读到的值 |
| --- | --- | --- | --- |
| 0 | 2 | `{3, 2, 3}` | 3 |
| 1 | 1 | `{3, 2, 3}` | 2 |
| 2 | 0 | `{3, 2, 3}` | 7 |

到第三次读取时，原来的 `7` 已经被第一次写回覆盖。下面让表达式保持惰性，直到 `evaluate` 才计算完整结果，最后一次性赋给目标。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <type_traits>

template<std::size_t N>
struct Samples {
    static constexpr std::size_t size = N;
    const std::array<int, N>& data;
    int operator[](std::size_t i) const { return data[i]; }
};

template<class E>
struct Reversed {
    static constexpr std::size_t size = E::size;
    E child;
    int operator[](std::size_t i) const { return child[size - 1 - i]; }
};

template<class E>
auto backwards(E e) { return Reversed<E>{e}; }

template<std::size_t N, class E>
void evaluate(std::array<int, N>& out, const E& expr) {
    static_assert(N == E::size, "input and destination lengths must match");
    std::array<int, N> snapshot{};
    for (std::size_t i = 0; i < N; ++i)
        snapshot[i] = expr[i];
    out = snapshot;
}

bool run_case() {
    std::array<int, 3> a{{1, 2, 3}}, b{};
    auto reverse = backwards(Samples<3>{a});
    auto twice = backwards(reverse);
    static_assert(std::is_same<decltype(twice),
                  Reversed<Reversed<Samples<3>>>>::value, "nested nodes");
    a[0] = 7;
    evaluate(b, twice);
    if (b != a) return false;
    evaluate(a, reverse);
    if (a != std::array<int, 3>{{3, 2, 7}}) return false;
    evaluate(a, reverse);
    std::array<int, 0> empty{};
    evaluate(empty, backwards(Samples<0>{empty}));
    return a == b && empty.empty();
}

int main() { return !run_case(); }
```

**定位读写干扰。** 试着去掉临时数组，改成直接写回。两次倒序构成恒等映射，写到独立的 `b` 仍然通过。第一个原地倒序测试却会失败。这个差异可以帮你区分下标计算错误和别名导致的数据破坏。

每次求值额外使用 `N` 个整数的空间。只做倒序时可以改用首尾交换节省空间，这里的临时数组也适用于其他读取顺序。空数组不会进入循环，因此不会执行无符号的 `size - 1 - i`。长度断言只能检查形状，源数组仍须存活到求值结束。

## 四、练习代码

- 0 - [组合节点时保存左右子表达式，索引时再对同一行求和。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/14-expression-templates/0.cpp)
- 1 - [把倒序下标传给子表达式，校验长度并用临时数组隔离读写。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/14-expression-templates/1.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/14-expression-templates/0.cpp`

```bash
d2x checker templates-14-expression-templates-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

借助 [C++14 返回类型推导](../cpp14/02-return-type-deduction.md)可以隐藏嵌套节点类型。也可尝试把工厂改为受约束的加号重载。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
