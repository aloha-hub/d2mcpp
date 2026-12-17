<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./06-sfinae.html
[English]: ../en/templates/06-sfinae.html

# 表达式替换失败 - SFINAE

尝试清空一个对象。如果它支持 `clear()` 就执行并报告成功，否则保留原值。C++11 扩展了表达式 SFINAE 的适用范围，可以用实际调用探测这个能力。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/sfinae) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/06-sfinae.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/06-sfinae/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

若把无条件的 `x.clear()` 放进已经选中的函数体，传入整数就会产生编译错误。提前在候选函数的声明中检查表达式，才有机会选用后备重载。

## 一、基础用法和场景

先看第二个实参 `0`。它与 `int` 精确匹配，转成 `long` 则需要转换。再看优先重载的尾置返回类型，`decltype` 检查左侧调用是否成立，内建逗号表达式的右侧把结果类型固定为 `bool`。

<!-- cpp-check: std=c++11 mode=run -->
```cpp

struct Counter {
    int n;
    void clear() { n = 0; }
};
struct Token { int clear() { return 1; } };

template<class T>
auto try_clear(T& x, int) -> decltype(static_cast<void>(x.clear()), bool{}) {
    x.clear();
    return true;
}

template<class T>
bool try_clear(T&, long) { return false; }

bool run_case() {
    Counter c{7};
    const Counter locked{8};
    int scalar = 9;
    Token token;
    return try_clear(c, 0) && c.n == 0 && try_clear(token, 0)
        && !try_clear(locked, 0) && locked.n == 8
        && !try_clear(scalar, 0) && scalar == 9;
}

int main() { return !run_case(); }
```

**推演结果**

`Counter` 清零。`Token` 的调用返回整数，丢弃这个值后仍然成功。对于常量计数器和整数，返回类型替换失败，只有 `long` 重载可用。`decltype` 中的调用不会执行。

## 二、真实案例 - MSVC STL `<xutility>`

[xutility · L2205-L2209](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L2205-L2209) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Container>
_NODISCARD _CONSTEXPR17 auto begin(const _Container& _Cont) noexcept(noexcept(_Cont.begin()))
    -> decltype(_Cont.begin()) {
    return _Cont.begin();
}
```

`begin` 把对常量容器的调用写进尾置返回类型。若该表达式合法，结果类型正是成员函数的返回类型。我们的版本多做了一步，将结果统一成 `bool`。

## 三、注意事项

把左侧转换为 `void` 能避免选中用户定义的逗号运算符。SFINAE 只处理替换直接语境中的失败，实例化其他模板时触发的错误仍可能终止编译。

## 进阶实验 · 按优先级读取队列长度

监控端要同时读取新旧队列。约定待处理数在 `0` 到 `INT_MAX` 之间，`-1` 表示没有可用接口。新接口 `pending()` 优先于旧接口 `count()`。有的旧队列恰好也有同名的通知函数，返回 `void`。

把过程拆成两个问题。先在返回类型中检查完整的转换表达式，移除替换失败的候选。随后比较剩下的重载。`Rank<2>` 继承 `Rank<1>`，后者又继承 `Rank<0>`。传入 `Rank<2>{}` 时，精确匹配优先，其次是到较近基类的转换。

| 对象 | 第 2 级 | 第 1 级 | 最终调用 |
| --- | --- | --- | --- |
| `Modern` | 可用 | 可用 | 第 2 级，返回 0 |
| `Legacy` | `void` 无法转成 `int` | 可用 | 第 1 级，返回 3 |
| `MutableOnly` | 需要非常量对象 | 缺少成员 | 第 0 级，返回 -1 |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <type_traits>

template<int N> struct Rank : Rank<N - 1> {};
template<> struct Rank<0> {};

template<class T>
auto pending(const T& q, Rank<2>) -> decltype(static_cast<int>(q.pending())) {
    return static_cast<int>(q.pending());
}

template<class T>
auto pending(const T& q, Rank<1>) -> decltype(static_cast<int>(q.count())) {
    return static_cast<int>(q.count());
}

template<class T>
int pending(const T&, Rank<0>) { return -1; }

struct Modern {
    mutable int reads;
    short pending() const { ++reads; return 0; }
    int count() const { return 42; }
};

struct Legacy {
    void pending() const {}
    int count() const { return 3; }
};

struct MutableOnly { int pending() { return 5; } };

bool run_case() {
    Modern q{0};
    using Start = Rank<2>;
    static_assert(std::is_same<decltype(pending(q, Start{})), int>::value,
                  "normalize the result");
    return pending(q, Start{}) == 0 && q.reads == 1
        && pending(Legacy{}, Start{}) == 3
        && pending(MutableOnly{}, Start{}) == -1 && pending(7, Start{}) == -1;
}

int main() { return !run_case(); }
```

**如何定位硬错误？** 只把第 2 级的返回类型改成 `decltype(q.pending(), int{})`。此时 `Legacy` 的通知函数也通过探测，等到编译函数体中的强制转换时才报错。看诊断指向声明还是函数体，就能判断失败是否发生在替换的直接语境中。

`reads` 最后等于 1，说明探测没有执行成员函数。这个接口只检查表达式是否合法，实际数值范围仍由队列保证。若读数可能超过 `int` 上限，就需要在转换前额外检查。

## 四、练习代码

- 0 - [在尾置返回类型中检查 clear 调用，丢弃其返回值并产生 bool 类型。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/06-sfinae/0.cpp)
- 1 - [构建三级标签，依次探测常量对象的 pending 和 count 能否转换为 int。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/06-sfinae/1.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/06-sfinae/0.cpp`

```bash
d2x checker templates-06-sfinae-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对比 [C++11 的条件重载](../cpp11/21-sfinae.md)。[检测惯用法](./15-detection-idiom.md)会把同类判断抽成可复用的谓词。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
