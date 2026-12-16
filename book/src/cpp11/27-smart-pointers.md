<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./27-smart-pointers.html
[English]: ../en/cpp11/27-smart-pointers.html

# 智能指针 - smart pointers

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

裸指针同时承担了「指向」和「拥有」两种语义, 而语言无法区分它们 —— 于是漏 delete、重复 delete、悬空指针成了 C++ 最经典的错误来源. 智能指针把「拥有」这件事显式化, 让所有权在类型系统里可见

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/memory) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/27-smart-pointers.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/27-smart-pointers/0.cpp) |  |

**为什么需要?**

| 裸指针的问题 | 智能指针的回答 |
| --- | --- |
| 不知道指向单个对象还是数组 | `unique_ptr<T>` 与 `unique_ptr<T[]>`, 类型上区分 |
| 不知道是否该由我销毁 | `unique_ptr` / `shared_ptr` 类型本身就表达「我拥有」 |
| 不知道用 `delete` 还是别的机制 | 删除器可以随指针一起保存 |
| 异常路径上漏掉销毁 | RAII, 出作用域必然释放 |
| 不知道是否已悬空 | `weak_ptr` 可以检测 |

**C++11 的三种**

| 类型 | 语义 | 复制 | 开销 |
| --- | --- | --- | --- |
| `unique_ptr<T>` | 独占所有权 | 禁止 | 常见无状态删除器实现可与裸指针等大 |
| `shared_ptr<T>` | 共享所有权(引用计数) | 允许 | 一个控制块 + 原子计数 |
| `weak_ptr<T>` | 观察, 不影响生命周期 | 允许 | 与 `shared_ptr` 同属一个控制块 |

## 一、unique_ptr: 独占所有权

### 基本用法

下例使用 C++14 的 [make_unique](../cpp14/08-make-unique.md)。C++11 可直接写 `std::unique_ptr<std::string> p(new std::string("hi"));`。

```cpp
auto p = std::make_unique<std::string>("hi");

p->size();          // 像裸指针一样用
*p == "hi";
if (p) { }          // 判空
```

出作用域自动释放, 异常路径也一样

### 只能移动, 不能拷贝

<!-- cpp-check: std=c++14 scope=main headers=memory,utility mode=run -->
```cpp
std::unique_ptr<int> a = std::make_unique<int>(1);
// std::unique_ptr<int> b = a;             // 错误: 不可拷贝
std::unique_ptr<int> b = std::move(a);     // ok: 转移所有权

a == nullptr;    // true —— 移动后源指针为空
```
<!-- cpp-check-after:
return a != nullptr || !b || *b != 1;
-->

这条限制正是它的语义来源: 「独占」意味着不可能有两个指针同时拥有同一个对象

### 工场函数的标准返回类型

```cpp
std::unique_ptr<Base> make_sock() {
    return std::unique_ptr<Base>(new Sock());
}

auto p = make_sock();   // 调用方自然获得所有权
```

为什么用 `unique_ptr` 而不是 `shared_ptr`? 因为它最轻量, 而且**可以随时转成 `shared_ptr`**:

```cpp
std::shared_ptr<Base> sp = make_sock();   // ok: unique_ptr → shared_ptr
```

反过来不行。所以工场函数返回 `unique_ptr` 是「给调用方最大选择自由」的做法

### 自定义删除器

```cpp
auto del = [](Investment* p) {
    makeLogEntry(p);
    delete p;
};

std::unique_ptr<Investment, decltype(del)> p(nullptr, del);
p.reset(new Stock());
```

注意两点:

- 删除器是 `unique_ptr` 的**第二模板参数**, 因此它会影响类型
- 删除器若是有状态的函数对象, 会让 `unique_ptr` 变大; **无捕获的 lambda** 常可被压缩，具体大小由实现决定, 优先用它

### 数组版本

```cpp
std::unique_ptr<int[]> arr(new int[10]);   // 自动用 delete[]
```

但**大多数情况下不该用**: `std::vector` / `std::array` / `std::string` 都更好。只有在对接 C 风格 API(返回裸数组指针)时才需要

## 二、shared_ptr 与 weak_ptr

### 引用计数

```cpp
auto a = std::make_shared<Node>("a");
a.use_count();          // 1

auto b = a;             // 拷贝 → 计数 +1
a.use_count();          // 2

b.reset();              // 释放一份 → 计数 -1
a.use_count();          // 1
```

规则: 拷贝构造/赋值 → +1; 析构/reset → -1; 计数归零时销毁对象

### 优先用 make_shared

```cpp
auto p1 = std::make_shared<T>(args);    // 一次分配(对象 + 控制块)
auto p2 = std::shared_ptr<T>(new T);    // 两次分配
```

`make_shared` 把对象与控制块放在一块内存里, 分配次数减半, 异常安全性也更好

### weak_ptr: 不拥有, 只观察

```cpp
std::weak_ptr<Node> w = a;      // 不影响引用计数
a.use_count();                  // 仍是 1

if (auto locked = w.lock()) {   // 活着才能拿到 shared_ptr
    locked->name;
}

a.reset();                      // 最后一个持有者释放
w.expired();                    // true —— 已过期
w.lock();                       // 返回空 shared_ptr
```

`weak_ptr` 的价值在于**它无法制造悬空指针**: 用之前必须 `lock()`, 而 `lock()` 会原子地检查对象是否还活着

### weak_ptr 的经典用途: 打破循环引用

```cpp
struct Node {
    std::shared_ptr<Node> next;
    std::weak_ptr<Node>   prev;    // 反向用 weak, 否则两个都不会被释放
};
```

两个 `shared_ptr` 互相指向会形成环, 引用计数永远不归零 —— 这是常见的共享所有权泄漏原因；错误的删除器、主动遗失所有权等其它错误也可能造成泄漏

## 三、Pimpl 惯用法

用 `unique_ptr` 把实现完全藏进 .cpp, 是「编译防火墙」的标准做法

### 头文件

```cpp
// car.h
struct EngineImpl;                    // 只前置声明

class Car {
public:
    Car();
    ~Car();                           // 必须在 .cpp 里定义
    Car(Car&&) noexcept;
    Car& operator=(Car&&) noexcept;

    Car(const Car&) = delete;         // 独占实现, 不拷贝
    int horsepower() const;

private:
    std::unique_ptr<EngineImpl> impl_;
};
```

### 实现文件

```cpp
// car.cpp
struct EngineImpl { int hp = 300; };

Car::Car() : impl_(std::make_unique<EngineImpl>()) {}
Car::~Car() = default;                // 这里 Impl 已完整
Car::Car(Car&&) noexcept = default;
Car& Car::operator=(Car&&) noexcept = default;
```

### 为什么析构不能写在头文件里

`unique_ptr` 的销毁需要 `delete` 指向的对象, 而 `delete` 需要**完整类型**。在头文件处 `EngineImpl` 还不完整, 所以析构必须放到 `.cpp` 里。写 `= default` 也一样 —— **位置**才是关键

移动赋值可能销毁目标的旧对象；移动构造没有旧目标对象，但构造清理语义也可能要求实例化子对象析构。因此把相关默认特殊成员定义放到 Impl 完整的实现文件中，是稳妥写法。

### 跨翻译单元验证（条款 22）

把下面三个文件分开编译。客户代码只看到前置声明，它仍可销毁和移动对象。若把析构函数的默认定义移回类内，客户翻译单元可能在实例化默认删除器时报出不完整类型。显式声明析构后还应按接口需要声明移动操作。

<!-- cpp-check: std=c++11 files=split mode=run -->
```cpp
// file: meter.hpp
#pragma once
#include <memory>
class Meter {
    struct State;
    std::unique_ptr<State> state;
public:
    Meter();
    ~Meter();
    Meter(Meter&&) noexcept;
    Meter& operator=(Meter&&) noexcept;
    int read() const;
};
// file: meter.cpp
#include "meter.hpp"
struct Meter::State { int value = 42; };
Meter::Meter() : state(new State) {}
Meter::~Meter() = default;
Meter::Meter(Meter&&) noexcept = default;
Meter& Meter::operator=(Meter&&) noexcept = default;
int Meter::read() const { return state->value; }
// file: client.cpp
#include "meter.hpp"
#include <utility>
int main() {
    Meter a, b;
    Meter c(std::move(a));
    b = std::move(c);
    return b.read() != 42;
}
```

移动赋值会先处理 b 旧有的资源。不要对已经移空的 a、c 调用这个只适用于持有状态对象的 `read`。

### 收益

| 收益 | 说明 |
| --- | --- |
| 编译依赖变少 | 头文件不再 `#include` 实现所需的所有头 |
| 改实现不重编 | 修改 `.cpp` 不影响使用方的目标文件 |
| ABI 更稳 | `Car` 的大小固定为一个指针 |
| 实现真正隐藏 | 使用方即使读头文件也看不到内部结构 |

## 四、真实案例 - STL 中的 unique_ptr 与自定义删除器

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/chrono`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/chrono) 与 [`stl/inc/memory`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/memory));`_NODISCARD` / `_STD` 等为库内部宏

### chrono 内部: 用 unique_ptr + 自定义删除器管理时区数据

时区数据库是 C 风格 API 返回的裸指针, 需要特殊方式释放。标准库用 `unique_ptr` 的第二模板参数承载删除器:

```cpp
// MSVC STL · stl/inc/chrono (有删节)
template <auto& _Get_tzdb_info, class... _Types>
_NODISCARD auto _Make_unique_tzdb_info(_Types&&... _Args) {
    const auto _Raw_ptr = _Get_tzdb_info(_STD forward<_Types>(_Args)...);

    using _Tzdb_info = remove_pointer_t<decltype(_Raw_ptr)>;

    unique_ptr<_Tzdb_info, _Tzdb_deleter<_Tzdb_info>> _Info{_Raw_ptr};
```

这段代码把本章的几个要点全用上了:

- `unique_ptr` 而不是 `shared_ptr` —— 独占足够, 也最轻
- 删除器是显式的模板参数 `_Tzdb_deleter` —— 不是 `delete`, 而是库自定义的释放逻辑
- 类型从裸指针推导出来(`remove_pointer_t`)—— 不手写

### vector 内部的裸指针分配: 为什么不用 shared_ptr

标准库内部管理动态数组时用的是**裸指针 + 自己的 RAII 逻辑**, 而不是智能指针:

```cpp
// MSVC STL · stl/inc/memory (有删节)
return unique_ptr<_Ty>(new _Elem[_Size]());
```

原因很实际: 容器需要精确控制**何时分配、何时释放、如何增长**, 且不能承受 `shared_ptr` 的引用计数开销。这提醒我们: 智能指针是**应用层**的好工具, 库实现里为了极致控制常常退回手工 RAII

> 小结: 默认用 `unique_ptr`; 真需要共享时才用 `shared_ptr`; 需要「观察但不延长生命周期」时用 `weak_ptr`. 三者都用 `make_*` 创建, 删除器优先用无捕获 lambda

## 五、注意事项

### 别用 shared_ptr 代替一切

`shared_ptr` 有引用计数开销(原子操作)、控制块内存开销, 而且**所有权变得模糊** —— 谁都不清楚谁负责。默认选 `unique_ptr`, 只在确实要共享时换成 `shared_ptr`

### shared_ptr 不是线程安全的「对象」

引用计数本身是原子的, 但**被指向的对象**并不因此获得线程安全。多线程读写同一个对象仍需自己加锁

### 不要用同一个裸指针构造两个 shared_ptr

```cpp
T* raw = new T();
std::shared_ptr<T> a(raw);
std::shared_ptr<T> b(raw);   // 灾难: 两个独立控制块 → 双重释放
```

要共享就从一个 `shared_ptr` 拷贝出来, 或者用 `make_shared`

### unique_ptr 作为函数参数要传值(并 move)

```cpp
void take(std::unique_ptr<T> p);   // 调用方必须 std::move, 语义清晰: 我接管了
void use(const std::unique_ptr<T>& p);   // 只是借用, 不接管
```

### 优先用 make_unique / make_shared

make_shared 通常可将对象与控制块合并分配。shared_ptr(new T) 的构造若因控制块分配失败而抛出，也负责清理传入对象；不能说这种失败本身会泄漏。C++17 前复杂实参求值交错的历史异常安全问题，应与构造函数自身失败区分

### C++14 才有 make_unique

`std::make_unique` 是 **C++14** 引入的(C++11 只有 `make_shared`)。在 C++11 里要自己包一层:

```cpp
// C++11 替代写法
std::unique_ptr<T> p(new T(args));
```

## 六、练习代码

### 练习代码主题

- 0 - [unique_ptr — 独占所有权 / 移动 / 自定义删除器 / reset](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/27-smart-pointers/0.cpp)
- 1 - [shared_ptr 与 weak_ptr — 引用计数 / 过期检测](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/27-smart-pointers/1.cpp)
- 2 - [Pimpl — 用 unique_ptr 隐藏实现](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/27-smart-pointers/2.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker smart-pointers
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:`unique_ptr` / `shared_ptr` / `weak_ptr` 为 C++11(取代 C++98 的 `auto_ptr`)
> **后续优化**:
> - **C++14**:`std::make_unique` 补齐(之前只有 `make_shared`), 见 [变量模板](../cpp14/04-variable-templates.md) 时代的写法
> - **C++17**:`shared_ptr` 支持数组类型 `shared_ptr<T[]>`
> - **C++20**:`std::make_unique_for_overwrite` / `std::make_shared_for_overwrite`
>
> **教学提示**:本课练习以 c++23 编译; `make_unique` 在 C++14 之后才可用, 但语义与 `shared_ptr` 版一致

## 七、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
