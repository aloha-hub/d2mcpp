<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./43-const-thread-safe.html
[English]: ../en/cpp11/43-const-thread-safe.html

# 让 const 成员函数线程安全 - const member functions and thread safety

> 系统学习并发请进入[并发编程实战](../concurrency/00-overview.md)，按线程、同步、内存模型、容器和线程池的顺序练习。

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`const` 成员函数常被当作「只读操作」, 于是大家默认它可以被多线程安全地并发调用。但 **`const` 只表达逻辑常量性, 完全不保证线程安全** —— 一旦函数内部有 `mutable` 缓存, 它就是普通的数据竞争

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/member_functions) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/43-const-thread-safe.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/43-const-thread-safe/0.cpp) |  |

**`const` 与线程安全是两件事**

| 概念 | 含义 |
| --- | --- |
| `const` 成员函数 | 调用方看到「对象状态不变」(逻辑常量性) |
| 线程安全 | 多线程并发调用不出错 |

两者**没有任何蕴含关系**。一个函数可以既 `const` 又不线程安全; 也可以既不 `const` 又线程安全

## 一、典型反例: 缓存型 const 函数

```cpp
class Polynomial {
public:
    using RootsType = std::vector<double>;

    RootsType roots() const {
        if (!rootsAreValid) {          // 缓存无效
            // ... 计算根 ...
            rootsAreValid = true;      // 写 mutable 成员
        }
        return rootVals;
    }

private:
    mutable bool rootsAreValid{false};
    mutable RootsType rootVals{};
};
```

这在逻辑上完全正确: 计算根不改变多项式的值, 所以 `roots()` 该是 `const`; 但要缓存结果, 就必须写 `mutable` 成员。

**问题**: 两个线程同时调用 `p.roots()`:

```cpp
Polynomial p;

// 线程 1
auto r1 = p.roots();
// 线程 2
auto r2 = p.roots();
```

两者都可能在写 `rootsAreValid` 和 `rootVals` —— 这就是**数据竞争的定义**, 行为未定义

注意这不是「计算结果可能不对」那么轻 —— 数据竞争在 C++ 里是 UB, 编译器可以做出任何假设

## 二、解法一: mutex

<!-- cpp-check: std=c++11 headers=vector,mutex,thread,type_traits mode=run -->
```cpp
class Polynomial {
public:
    using RootsType = std::vector<double>;
    RootsType roots() const {
        std::lock_guard<std::mutex> g(m);   // 加锁
        if (!rootsAreValid) {
            // 计算
            rootsAreValid = true;
        }
        return rootVals;
    }

private:
    mutable std::mutex m;                    // mutex 要 mutable
    mutable bool rootsAreValid{false};
    mutable RootsType rootVals{};
};
```
<!-- cpp-check-after:
static_assert(!std::is_move_constructible<Polynomial>::value, "mutex is not movable");
int main() {
    Polynomial value;
    std::vector<double> first, second;
    std::thread a([&] { first = value.roots(); });
    std::thread b([&] { second = value.roots(); });
    a.join(); b.join();
    return !first.empty() || !second.empty();
}
-->

### 为什么 mutex 要 mutable

`lock_guard` 会对 mutex 调用 `lock()` / `unlock()`, 而这两个都是**非 const** 操作。但在 `const` 成员函数里, 所有成员都被视为 const —— 所以 mutex 必须声明为 `mutable`

### 副作用: 隐式拷贝与移动都可能不可用

std::mutex 不可拷贝，也不可移动。包含它的 Polynomial 通常也没有可用的隐式拷贝/移动；若确需这些语义，应自行设计同步、状态复制和新 mutex 的构造。

这是有意的: 拷贝一个带 mutex 的对象, 语义上很模糊(锁的状态怎么拷?)。若要可控, 应自己写拷贝构造, 并在其中构造一个新 mutex

## 三、解法二: atomic(仅限单个变量)

如果只是统计调用次数, 用 `std::atomic` 更轻:

```cpp
class Point {
public:
    double distanceFromOrigin() const noexcept {
        ++callCount;                     // 原子递增
        return std::sqrt(x * x + y * y);
    }

private:
    mutable std::atomic<unsigned> callCount{0};
    double x = 0, y = 0;
};
```

`std::atomic` 通常比 mutex 的加解锁开销小。atomic<unsigned> 同样不可拷贝、不可移动，Point 的隐式拷贝/移动通常也不可用；需要时应明确定义业务语义

## 四、关键陷阱: 两个变量的缓存不能用 atomic 解决

这是一个很容易犯的错误。假设想用两个 `atomic` 缓存:

```cpp
class Widget {
public:
    int magicValue() const {
        if (cacheValid) return cachedValue;
        auto val1 = expensiveComputation1();
        auto val2 = expensiveComputation2();
        cachedValue = val1 + val2;       // 第一步
        cacheValid  = true;              // 第二步
        return cachedValue;
    }

private:
    mutable std::atomic<bool> cacheValid{false};
    mutable std::atomic<int>  cachedValue{0};
};
```

**问题**: 线程 A 刚执行完第一步、还没执行第二步; 线程 B 进来看到 `cacheValid == false`, 于是又算了一遍昂贵的计算。可能出现重复计算；是否允许取决于计算副作用、缓存失效协议和业务要求

### 交换顺序会更糟

```cpp
cacheValid  = true;                  // 第一步
return cachedValue = val1 + val2;    // 第二步
```

现在可能出现: 线程 A 设了 `cacheValid = true` 但还没写 `cachedValue`; 线程 B 看到有效, 直接返回 `cachedValue` —— 尚未更新的初值 0 或旧值（cachedValue 已经初始化）。这比「重复计算」严重得多

### 结论

需要整体互斥时，mutex 是容易证明正确的入门方案。特定问题也可用 call_once、合适的原子发布协议等解决；不能仅凭变量个数断言必须 mutex:

```cpp
class Widget {
public:
    int magicValue() const {
        std::lock_guard<std::mutex> guard(m);
        if (cacheValid) return cachedValue;
        auto val1 = expensiveComputation1();
        auto val2 = expensiveComputation2();
        cachedValue = val1 + val2;
        cacheValid  = true;
        return cachedValue;
    }

private:
    mutable std::mutex m;
    mutable int  cachedValue = 0;         // 不再需要 atomic
    mutable bool cacheValid{false};       // 不再需要 atomic
};
```

注意: 一旦用了 mutex, 内部变量就**不需要** `atomic` 了 —— mutex 已经提供了互斥与内存序保证

## 五、真实案例 - STL 中的 const 与 mutable

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector));`_CONSTEXPR20` 等为库内部宏, 阅读时可忽略

### const 成员函数: 只是「不改变可观察状态」

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 void clear() noexcept {
    this->_Orphan_all();
    this->_Myvec.clear();
    this->_Mysize = 0;
}
```

`clear()` 是**非 const** —— 因为它确实改变了容器。而 `size()` / `empty()` 这类是 `const`, 因为它们不改变任何状态

语言层面的 const 不自动提供同步，但标准库另有数据竞争契约：同一容器上的 const 操作及若干视为 const 的操作可并发使用；实现不必靠每次加锁实现这些保证。

不同元素的并发修改也有相应支持（vector<bool> 除外），但必须遵守具体操作的迭代器失效和数据竞争规则。改变容器结构、冲突访问同一元素，以及用户提供的比较器/元素操作，仍要单独分析。不能概括为“只要有人写，同一容器的任何读都非法”。

> 小结: `const` 是给**接口约定**用的, 不是给并发用的. 如果你的 const 成员函数内部会写 `mutable` 成员, 就必须自己加同步; 同步方案按所需的原子性、发布关系和互斥协议选择；多个变量需要整体互斥时 mutex 通常是简单的起点

## 六、注意事项

### 单线程类可以不考虑

如果确定某个类只会在单线程使用, 那么它的 const 函数不需要同步。但正如原著所说, 这种场景越来越少 —— 库代码尤其不能这样假设

### mutable 应尽量少用

`mutable` 打开了「const 函数里也能写成员」的门, 这个门一开就容易忘记同步。审查代码时, 见到 `mutable` 就应该问一句: 这里有并发吗?

### 锁的粒度

对整个函数加锁最简单, 但可能过粗。例如:

```cpp
RootsType roots() const {
    {
        std::lock_guard<std::mutex> g(m);
        if (rootsAreValid) return rootVals;     // 命中缓存: 只需读
    }
    // 未命中: 在锁外做昂贵计算, 再进锁写回
    // 但要注意 double-check 的正确性(通常需要更多同步)
}
```

**注意**: 上面的「锁外计算」需要额外小心(可能出现重复计算, 或用 `call_once`)。不确定时优先选简单的全函数加锁

### 别在 const 函数里返回内部数据的引用

```cpp
const std::vector<double>& roots() const {
    std::lock_guard<std::mutex> g(m);
    return rootVals;      // 锁已释放, 调用方拿到的引用可能被别的线程改!
}
```

这是本章最隐蔽的陷阱: **锁的作用域与返回引用的生命周期不匹配**。要么返回值拷贝, 要么让调用方负责同步

### atomic 的内存序

默认 `memory_order_seq_cst` 是最强保证。理解内存序需要额外学习, 但**除非你确实需要放宽**, 否则保持默认就是安全的

### C++20 的新工具

`std::atomic<T>::wait` / `notify_one` 能实现轻量等待; `std::counting_semaphore` / `std::latch` 提供了更多同步原语。但它们都不改变「const 不等于线程安全」这条基本原则

## 七、练习代码

### 练习代码主题

- 0 - [const 与线程安全 — mutable 缓存竞争 / atomic 计数 / mutex 保护多变量](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/43-const-thread-safe/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker const-thread-safe
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11(并发内存模型让「数据竞争」成为正式术语)
> **后续优化**:
> - **C++11**:`std::atomic` / `std::mutex` 进入标准库, 使 const 函数的同步成为可能
> - **C++20**:`std::atomic<T>::wait` / `notify_all`、`std::latch`、`std::counting_semaphore`
> - **C++20**:`std::osyncstream` 让并发输出不再交错
>
> **教学提示**:本课与 [并发用 atomic, 特殊内存才用 volatile](./41-atomic-vs-volatile.md) 配合阅读 —— 那章讲 atomic 的能力边界, 这章讲为什么有两个变量时原子操作不够

## 八、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
