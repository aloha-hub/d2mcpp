<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./09-index-sequence.html
[English]: ../en/cpp14/09-index-sequence.html

# 按下标展开元组 - index_sequence

日志行是 `tuple<int, char, int>`，索引只收尾列和首列。C++14 的 `integer_sequence` 能把一组编译期整数交给函数模板，不必为每种列数重复写代码。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/integer_sequence) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/09-index-sequence.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/09-index-sequence/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

运行时循环中的 `i` 不能作为 `get<i>` 的模板实参，各列还可能有不同类型。把顺序编码在类型里，编译器就能逐列实例化正确的访问。

## 一、基础用法和场景

先手写 `<2, 0>` 做投影，再用 `index_sequence_for<T...>` 生成从 0 到列数减一的完整序列。空序列对应零个实参。省略号跟在要重复的整个表达式后。

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <tuple>
#include <utility>
#include <cstddef>

template<class Tuple, std::size_t... I>
auto select_fields(const Tuple& row, std::index_sequence<I...>) {
    return std::make_tuple(std::get<I>(row)...);
}

template<class... T>
auto copy_fields(const std::tuple<T...>& row) {
    return select_fields(row, std::index_sequence_for<T...>{});
}

bool run_case() {
    auto row = std::make_tuple(8, 'x', 13);
    auto keys = select_fields(row, std::index_sequence<2, 0>{});
    return keys == std::make_tuple(13, 8) && copy_fields(row) == row
        && copy_fields(std::tuple<>{}) == std::tuple<>{};
}

int main() { return !run_case(); }
```

**推演结果**

第一处展开相当于 `make_tuple(get<2>(row), get<0>(row))`。投影结果是两个整数，字符列不会出现。完整序列则是 `<0, 1, 2>`，空行也能复制，无须递归终止重载。

## 二、真实案例 - MSVC STL `<utility>`

[utility · L57-L64](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/utility#L57-L64) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <size_t... _Vals>
using index_sequence = integer_sequence<size_t, _Vals...>;

_EXPORT_STD template <size_t _Size>
using make_index_sequence = make_integer_sequence<size_t, _Size>;

_EXPORT_STD template <class... _Types>
using index_sequence_for = make_index_sequence<sizeof...(_Types)>;
```

`index_sequence` 固定整数类型为 `size_t`。`index_sequence_for` 只读取类型包长度，完全不访问对象。

## 三、注意事项

示例对普通值做拷贝，不能直接复制独占指针。传入 `reference_wrapper` 时 `make_tuple` 还会解包为引用。展开保证参数位置，实参求值先后顺序另有规则，不要在投影表达式里修改同一计数器。

## 四、练习代码

- 0 - [展开 get 表达式并从类型包生成完整下标序列。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/09-index-sequence/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp14/tests/09-index-sequence/0.cpp`

```bash
d2x checker cpp14-09-index-sequence-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++17 的 [apply](../cpp17/15-apply-invoke.md) 可以直接展开全部列去调用函数，选列和重排仍适合用下标序列。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
