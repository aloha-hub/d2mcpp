<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./34-pass-by-value.html
[English]: ../en/cpp11/34-pass-by-value.html

# 可拷贝且移动廉价的参数按值传递 - pass by value

「用户定义类型应该按 `const&` 传递」是 C++ 的第一条铁律, 但它有例外: **当函数一定会拷贝这个参数, 且移动很廉价时, 按值传递反而更好** —— 而且能让代码少一半

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/move) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/34-pass-by-value.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/34-pass-by-value/0.cpp) |  |

**三种写法对比**

```cpp
// 方式一: 两个重载
void add(const std::string& v) { items_.push_back(v); }
void add(std::string&& v)      { items_.push_back(std::move(v)); }

// 方式二: 通用引用模板
template<typename T>
void add(T&& v) { items_.push_back(std::forward<T>(v)); }

// 方式三: 按值(本章推荐)
void add(std::string v) { items_.push_back(std::move(v)); }
```

## 一、三种方式的开销对比

### 方式一: 两个重载

| 调用 | 开销 |
| --- | --- |
| 左值 | 1 次拷贝 |
| 右值 | 1 次移动 |

效率最优, 但代价是**两个函数**: 两份声明、两份实现、两份文档、两处维护

### 方式二: 通用引用模板

| 调用 | 开销 |
| --- | --- |
| 左值 | 1 次拷贝 |
| 右值 | 1 次移动 |

效率同样最优, 且只有一个函数。但带来一堆问题:

- 必须写在头文件里(模板)
- 可能为多种类型实例化(代码膨胀)
- 遇到 [完美转发的失败情形](./31-forwarding-failures.md)
- 参数不合法时错误信息爆炸(见 [通用引用的重载陷阱](./25-universal-reference-overload.md))

### 方式三: 按值

| 调用 | 开销 |
| --- | --- |
| 左值 | 1 次拷贝 + 1 次移动 |
| 右值 | 0 次拷贝 + 1 次移动 |

看到那个「+1 次移动」了吗? 这就是按值的代价。但由于移动很廉价(对 `std::string`、容器等只是搬指针), 这个代价通常可以忽略

**关键前提**: 函数体内一定要 `std::move` 进目标位置:

```cpp
void add(std::string v) {
    items_.push_back(std::move(v));   // 少了这个 move 就白搭
}
```

不加 `std::move` 的话, `v` 是左值, `push_back` 会**再拷贝一次** —— 那就成了 2 次拷贝, 比方式一差得多

## 二、为什么这样是安全的

可能担心: 「按值传参意味着拷贝, 那不就慢了吗?」

实际上, 对于**右值实参**, 形参是移动构造出来的, 不是拷贝:

```cpp
Widget w;
std::string name("Bart");

w.add(name);              // 左值 → 拷贝构造形参
w.add(name + " Jenne");   // 右值 → 移动构造形参(没有拷贝!)
```

这是 C++11 带来的变化: C++98 里按值传参永远拷贝, C++11 起「左值拷贝、右值移动」

## 三、适用条件

按值传递**不是万能的**, 需要同时满足:

| 条件 | 说明 |
| --- | --- |
| 参数**一定会被拷贝** | 如果只是读取, 按 `const&` 更好(省掉那次移动) |
| 类型**可拷贝** | 只能移动的类型(如 `unique_ptr`)应传 `&&` 或按值+move, 语义不同 |
| **移动廉价** | 若移动不廉价(如 `std::array`), 那一次移动可能很贵 |

如果只是「读一下参数」, 不要用按值:

```cpp
void print(const std::string& v);   // 只读 → 用 const&
void add(std::string v);            // 一定会存起来 → 按值更好
```

## 四、真实案例 - STL 中的按值参数

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/vector));`_CONSTEXPR20` / `_STD` 等为库内部宏, 阅读时可忽略

### vector 的 push_back 为什么是重载而不是按值

`std::vector::push_back` 用的是**方式一(两个重载)** 而非按值:

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 void push_back(const _Ty& _Val) {
```

原因很实际: `push_back` 的调用频率极高, 且对左值场景来说「1 次拷贝」严格优于「1 次拷贝 + 1 次移动」。标准库对热点路径会追求这最后一点效率

而普通业务代码里, 那一次移动的开销通常远小于「维护两个函数」的成本 —— 这就是本章建议适用范围的边界

### 按值构造的标准库例子

标准库在构造函数里更倾向于按值 + move:

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 vector() noexcept(is_nothrow_default_constructible_v<_Alty>) : _Mypair(_Zero_then_variadic_args_t{}) {
```

构造函数只在创建时调用一次, 且往往需要保存参数, 这种场景下按值 + move 既简洁又足够快

> 小结: 「按值传参」不是要推翻「用户类型按 `const&` 传递」, 而是补上它的一个例外. 判断依据就三条: 一定会拷贝、移动廉价、可拷贝. 三条都满足时, 按值让代码少一半, 性能损失可以忽略

## 五、注意事项

### 别忘了函数体内的 std::move

```cpp
void bad(std::string v)  { items_.push_back(v); }            // 2 次拷贝!
void good(std::string v) { items_.push_back(std::move(v)); } // 1 拷贝 + 1 移动
```

这是使用按值传参最常见的失误

### 只能移动的类型不适用

```cpp
void take(std::unique_ptr<T> p);    // 按值 = 转移所有权
```

语义上这会「吃掉」调用方的指针。若意图不是接管所有权, 应该传 `const unique_ptr<T>&` 或裸指针/引用

### 大对象先测再决定

对 `std::array<T, N>` 这类移动不廉价(线性复杂度)的类型, 按值会带来显著的移动开销, 见 [对移动操作的清醒认识](./30-move-assumptions.md)

### 不要用按值来「避免引用悬垂」

有人为了安全把所有参数改成按值。这会让只读场景产生完全不必要的拷贝。正确做法是按语义选:**要保存就按值, 只读就 `const&`**

### 多态类型按值会切片

```cpp
void f(Base b);        // 传 Derived 会被切片!
```

多态类型几乎永远不该按值传递。这条限制优先于本章建议

### 与「传 const&」的取舍表

| 函数对参数的处置 | 推荐写法 |
| --- | --- |
| 只读取 | `const T&` |
| 一定存起来(拷贝), T 移动廉价 | **按值 + move** |
| 一定存起来, T 移动昂贵 | `const T&` + `T&&` 两个重载 |
| 转移所有权 | `T&&` 或按值 |
| 多态基类 | `const T&` 或指针 |

## 六、练习代码

### 练习代码主题

- 0 - [按值传参 — 左值拷贝 / 右值移动 / 与双重重载的对比](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/34-pass-by-value/0.cpp)

### 练习代码自动检测命令

<details>
<summary>还没有 d2x?点击展开获取方式</summary>

```bash
# 1. 安装 xlings(Linux / macOS)
curl -fsSL https://raw.githubusercontent.com/openxlings/xlings/main/tools/other/quick_install.sh | bash
# Windows PowerShell:
# irm https://raw.githubusercontent.com/openxlings/xlings/main/tools/other/quick_install.ps1 | iex

# 2. 安装 d2x 并拉取本教程
xlings install d2x -y
d2x install d2mcpp

# 3. 进入项目目录 & 运行检查命令
cd d2mcpp
```

</details>

```
d2x checker pass-by-value
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11(移动语义让按值传参变得可行)
> **后续优化**:
> - **C++11**:右值实参会移动构造形参, 这是本章成立的根基
> - **C++17**:保证复制省略, 部分临时对象根本不产生
> - **C++20**:`requires` 可以约束「必须可移动」这一前提
>
> **教学提示**:本课需要先理解 [移动语义](./05-move-semantics.md) 与 [对移动操作的清醒认识](./30-move-assumptions.md)

## 七、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
