<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./08-make-unique.html
[English]: ../en/cpp14/08-make-unique.html

# 工厂与初始化 - make_unique

C++14 增加 `std::make_unique`。把一行 `new` 改写成工厂调用时，最容易漏掉的是括号改变了哪个构造函数被选中。对应条款 7、18、21。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/memory/unique_ptr/make_unique) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/08-make-unique.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/08-make-unique/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

假设一行缓存要么是三个相同的采样值，要么是两次独立的采样。`vector<int>(3, 8)` 和 `vector<int>{3, 8}` 都能通过编译，长度却不同。用工厂管理所有权的同时还要表达构造意图。

## 一、基础用法和场景

工厂把参数转发到圆括号中。花括号列表本身没有可供普通转发引用推导的类型。这里先构造有明确类型的 `Row`，再把它移动到独占对象中。数组重载接收运行期长度。

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <memory>
#include <vector>
#include <utility>

bool run_case() {
    using Row = std::vector<int>;
    auto repeated = std::make_unique<Row>(3, 8);
    auto listed = std::make_unique<Row>(Row{3, 8});
    auto scratch = std::make_unique<int[]>(3);
    auto owner = std::move(repeated);
    return !repeated && *owner == Row{8, 8, 8}
        && *listed == Row{3, 8} && scratch[0] == 0 && scratch[2] == 0;
}

int main() { return !run_case(); }
```

**推演结果**

第一行得到三个 8，第二行得到 3 和 8。`int[]` 版本对元素做值初始化，读到零。移动后原指针为空，数据仍由新指针拥有。把断言缩成“指针非空”就测不出构造差异。

## 二、真实案例 - MSVC STL `<memory>`

[memory · L3671-L3673](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L3671-L3673) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_NODISCARD_SMART_PTR_ALLOC _CONSTEXPR23 unique_ptr<_Ty> make_unique(_Types&&... _Args) { // make a unique_ptr
    return unique_ptr<_Ty>(new _Ty(_STD forward<_Types>(_Args)...));
}
```

注意 `new _Ty(...)` 的圆括号和参数包上的 `forward`。这也解释了为什么传两个整数不会自动改走列表构造。

## 三、注意事项

`make_unique<int[3]>` 被禁用。若资源需要自定义释放操作，选择带删除器的 `unique_ptr`。C++17 改变函数实参求值的交错规则，旧标准中多个裸资源实参之间的异常隐患不能原样套到新标准上。

## 四、练习代码

- 0 - [分别构造重复值、显式列表和运行期长度数组。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/08-make-unique/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp14/tests/08-make-unique/0.cpp`

```bash
d2x checker cpp14-08-make-unique-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++11 已有 [unique_ptr](../cpp11/27-smart-pointers.md) 和 `make_shared`。C++20 的 `make_unique_for_overwrite` 使用默认初始化，基本类型元素要先写后读。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
