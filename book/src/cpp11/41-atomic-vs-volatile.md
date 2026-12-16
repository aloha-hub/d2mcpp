<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./41-atomic-vs-volatile.html
[English]: ../en/cpp11/41-atomic-vs-volatile.html

# 并发用 atomic, 特殊内存才用 volatile

> 系统学习并发请进入[并发编程实战](../concurrency/00-overview.md)，按线程、同步、内存模型、容器和线程池的顺序练习。

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`volatile` 大概是 C++ 里最被误解的关键字。它在 Java 和 C# 中有并发含义, 于是很多人以为 C++ 里也一样 —— **但 C++ 的 `volatile` 与并发毫无关系**

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/41-atomic-vs-volatile.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/41-atomic-vs-volatile/0.cpp) |  |

**两者的职责**

| 特性 | 保证什么 | 用于 |
| --- | --- | --- |
| `std::atomic` | 原子性 + 内存顺序(限制重排序) | 多线程共享数据 |
| `volatile` | 只阻止编译器优化掉访问 | 特殊内存(内存映射 I/O、信号处理) |

## 一、atomic 保证原子性

<!-- cpp-check: std=c++11 headers=atomic scope=main mode=run -->
```cpp
std::atomic<int> ai{0};

ai = 10;         // 原子写
int v = ai;      // 原子读
++ai;            // 原子的读-改-写(RMW)
```
<!-- cpp-check-after:
return v != 10 || ai.load() != 11;
-->

任何时刻其他线程读取 `ai`, 只可能看到 0、10、11 之一, 不会是「中间状态」

### 原子性的范围很小

```cpp
std::cout << ai;
```

这一行只有「读取 `ai`」是原子的。**从读到输出之间**, 另一个线程可能已经改了 `ai`。对这条语句没影响(`<<` 按值接收参数), 但要理解原子性的边界

### RMW 是 atomic 最有价值的部分

`++ai`、`--ai`、`fetch_add` 这些 read-modify-write 操作**整体原子**。这是 `atomic` 相对 `volatile` 最直接的差别

## 二、volatile 不保证任何并发性质

```cpp
volatile int vi{0};

vi = 10;
++vi;
```

如果其他线程同时读写 `vi`, 这是**数据竞争 → 未定义行为**。`volatile` 对此毫无帮助

### 为什么 ++ 在 volatile 上会丢更新

`++vi` 实际包含三步:

1. 读取 `vi`
2. 加 1
3. 写回

两个线程交错执行时:

| 时刻 | 线程 A | 线程 B | vi 的值 |
| --- | --- | --- | --- |
| 1 | 读到 0 | | 0 |
| 2 | | 读到 0 | 0 |
| 3 | 写回 1 | | 1 |
| 4 | | 写回 1 | 1 |

两次自增, 结果却是 1。这就是数据竞争

### 用 atomic 的同一段代码

```cpp
std::atomic<int> counter{0};

// 两个线程各 ++ 1000 次
// 最终一定是 2000
```

## 三、atomic 还保证内存顺序

这是比原子性更容易被忽略的能力。

<!-- cpp-check: std=c++11 headers=atomic,thread mode=run -->
```cpp
std::atomic<bool> ready{false};
int data = 0;

int main() {
    std::thread producer([] {
        data = 42;
        ready.store(true, std::memory_order_release); // 发布数据
    });
    while (!ready.load(std::memory_order_acquire)) { std::this_thread::yield(); }
    int observed = data; // 读到发布值后，写 data 的操作已与这里建立同步
    producer.join();
    return observed != 42;
}
```

编译器看到的是「两个无关的赋值」, **理论上可以重排**。底层硬件也可能重排。若 `ready` 不是 `atomic`, 消费者可能在 `data = 42` 生效之前就看到 `ready == true`, 而对普通 ready/data 的无同步并发访问会形成数据竞争；不能仅按一种可能的指令重排解释其结果

原子操作默认使用 seq_cst；上例显式使用 release store 与读到该发布值的 acquire load 配对发布普通数据。relaxed 写本身不发布前面的普通数据。原子性与跨对象同步要分别说明。

`volatile` **不提供**这种跨线程的顺序保证(它只约束编译器对该变量的访问方式)

## 四、volatile 的正确用途

那 `volatile` 到底该用在哪?

| 场景 | 说明 |
| --- | --- |
| 内存映射 I/O | 读写设备寄存器, 每次访问都必须真的到「内存」, 不能被优化掉或合并 |
| 信号处理 | 信号处理函数里访问的变量 |
| 与外部硬件约定的内存 | 硬件可能在你不知情时改变该位置的值 |

共同点: **不是多线程数据共享**, 而是「这块内存可能被编译器看不见的东西改变」

```cpp
// 典型: 轮询硬件状态寄存器
volatile std::uint32_t* status = reinterpret_cast<volatile std::uint32_t*>(0x4000'0000);
while ((*status & 0x1) == 0) { }    // 每次都真的去读
```

如果去掉 `volatile`, 编译器可能把读取提到循环外面 —— 因为「循环里没人改它」。而实际是硬件在改

## 五、真实案例 - STL 中的 atomic 实现

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/atomic`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/atomic))

### atomic 的读-改-写依赖平台原子指令

```cpp
// MSVC STL · stl/inc/atomic (有删节)
_NODISCARD _Ty fetch_add(const _Ty _Operand, const memory_order _Order = memory_order_seq_cst) noexcept {
```

`fetch_add` 的存在本身就说明了问题: 它把「读-改-写」封装成**一个**操作. 这正是 `vi++` 做不到的 —— 后者是三条独立指令, 中间可以被其他线程插入

### 默认内存序是 seq_cst

注意默认参数 `memory_order_seq_cst`(顺序一致性), 这是最强的保证, 也是性能最保守的选择。需要更高性能时才放宽为 `relaxed` / `acquire` / `release`

> 小结: 判断该用哪个, 只看一个问题 —— **这块内存会被别的线程访问吗?** 会, 用 `std::atomic`(或 mutex); 不会, 只是被编译器看不见的东西修改, 用 `volatile`

## 六、注意事项

### 不要把 volatile 当同步手段

这是最常见的错误。`volatile bool stop` 用来「通知线程退出」在 C++ 里是错的 —— 其他线程可能永远看不到更新, 且存在数据竞争

### atomic 不等于线程安全

```cpp
std::atomic<std::string*> ptr;   // 指针本身原子, 指向的字符串不是
```

`atomic<T>` 只保证对 `T` 对象的访问原子, 不保证 `T` **内部**的数据线程安全

### atomic 通常需要 T 是可平凡拷贝的

std::atomic<vector<int>> 不满足通用 atomic 模板的类型要求，不能合法实例化；通用模板要求 trivially_copyable 等性质。指针和 shared_ptr 等另有特化，不能将所有 atomic 形式用一句“通常支持”概括。需要保护复合对象时用 mutex

### volatile 与 atomic 可以叠加

```cpp
volatile std::atomic<int> x;    // 这种声明不自动成为可移植的 MMIO 原子寄存器接口
```

MMIO 需要平台规定的访问宽度、指令和屏障等协议；volatile 与 atomic 的叠加并不提供通用的设备寄存器保证。

### 无锁不等于快

`std::atomic` 常用 CAS 循环实现, 高竞争下可能比 mutex 更慢。选择依据应该是「是否需要无锁」而不是「以为无锁更快」

### C++20 的新工具

`std::atomic<T>::wait` / `notify_one` 提供了轻量的等待/通知, 有时可替代条件变量。`std::atomic_ref` 允许对普通对象做原子访问而不改变其类型

## 七、练习代码

### 练习代码主题

- 0 - [atomic vs volatile — 原子自增 / CAS / RMW / 顺序保证](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/41-atomic-vs-volatile/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker atomic-vs-volatile
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:`std::atomic` 为 C++11; `volatile` 自 C 时代就有
> **后续优化**:
> - **C++20**:`std::atomic<T>::wait` / `notify_one` / `notify_all`
> - **C++20**:`std::atomic_ref` —— 对普通对象做原子访问
> - **C++20**:`std::atomic_flag::test` 与更完善的内存序工具
>
> **教学提示**:本课练习以 c++23 编译; 练习中的并发自增不加同步也能正确, 正是 `atomic` 的价值所在

## 八、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
