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

## 四、练习代码

- 0 - [在尾置返回类型中检查 clear 调用，丢弃其返回值并产生 bool 类型。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/06-sfinae/0.cpp)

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
