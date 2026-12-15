<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./36-task-based.html
[English]: ../en/cpp11/36-task-based.html

# 优先基于任务而非基于线程 - prefer task-based programming

C++11 把并发整合进了语言与标准库, 这是 C++ 历史上第一次可以用标准库写跨平台多线程程序. 但有了 `std::thread` 不等于应该直接用它 —— **基于任务**的 `std::async` 在绝大多数场景下是更好的选择

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/async) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/36-task-based.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/src/cpp11/tests/36-task-based/0.cpp) |  |

**两种写法**

```cpp
int doAsyncWork();

// 基于线程
std::thread t(doAsyncWork);

// 基于任务
auto fut = std::async(doAsyncWork);
```

**「线程」这个词有三种含义**

| 概念 | 说明 |
| --- | --- |
| **硬件线程** | CPU 核心实际并行执行的单元 |
| **软件线程** | 操作系统调度的线程, 数量可多于硬件线程 |
| **`std::thread`** | C++ 中的**句柄对象**, 可能对应也可能不对应一个软件线程 |

第三点的细节: `std::thread` 有四种状态 —— 默认构造(空句柄)、已 move 出去、已 join、已 detach

## 一、基于任务的两个决定性优势

### 优势一: 能拿到返回值

```cpp
// 基于线程: 拿不到返回值
int result;
std::thread t([&result] { result = doAsyncWork(); });
t.join();

// 基于任务: 直接取
auto fut = std::async(doAsyncWork);
int result = fut.get();
```

### 优势二: 异常能传回调用方

这一点更关键。**基于线程的版本里, 任务抛异常会直接 `std::terminate`**:

```cpp
int risky() { throw std::runtime_error("boom"); }

std::thread t(risky);      // 任务抛异常 → 整个程序终止
```

而基于任务的版本, 异常会被捕获并存入共享状态, 直到 `get()` 时才重新抛出:

```cpp
auto fut = std::async(risky);
try {
    fut.get();             // 异常在这里重新抛出
} catch (const std::runtime_error& e) {
    // 可以正常处理
}
```

这是 `std::async` 相对 `std::thread` 最重要的能力 —— 它让异步任务的错误处理回到正常的 try/catch 体系里

## 二、线程资源与超额订阅

### 线程是有限资源

```cpp
int doAsyncWork() noexcept;      // 即使标了 noexcept
std::thread t(doAsyncWork);      // 仍可能抛 std::system_error(线程资源耗尽)
```

这是一个容易忽略的细节: `noexcept` 修饰的是**任务函数**, 而这里抛异常的是**创建线程**这个动作

### 超额订阅的代价

当软件线程多于硬件线程时, 系统要不断做上下文切换:

- CPU cache 中上次线程的数据被换出, 需要重新加载
- 新线程的 cache 数据覆盖旧数据
- 频繁的缓存失效带来额外开销

而「软件线程 : 硬件线程」的最佳比例**取决于负载类型**(IO 密集 vs 计算密集)、切换开销、cache 效率, 还依赖具体机器。这意味着在一个平台上调好的参数, 换机器就未必成立

### std::async 把这件事交给库

```cpp
auto fut = std::async(doAsyncWork);
```

`std::async` **不保证**开启新线程, 它只承诺「函数会被执行」。具体是否开线程、在哪个线程执行, 由库的调度器决定 —— 而调度器能看到全局所有任务, 比应用层更有条件做出好决策

现代实现通常用线程池 + 工作窃取(work-stealing)来避免超额订阅与负载不均。标准并不要求这些技术, 但主流实现都采用了

## 三、真实案例 - STL 中的并发基础设施

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/thread`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/thread))

### std::thread 只是原生线程的薄封装

标准库的 `std::thread` 内部几乎全部工作都委托给平台 API:

```cpp
// MSVC STL · stl/inc/thread (有删节)
class thread { // class for observing and managing threads
public:
    class id;
    using native_handle_type = void*;
```

注意 `native_handle_type = void*` —— 这就是「C++ 线程是平台线程的句柄」的直接证据。也正因为它是薄封装, `std::thread` 才能通过 `native_handle()` 暴露优先级、affinity 这类标准 API 没有的能力

### 为什么这个设计暗示了「优先用任务」

`std::thread` 的职责边界非常清楚: **只负责创建和回收**, 不负责结果、不负责异常、不负责调度。这三件事都被留给了使用方(或 `async`/`future`)。这正是本章建议的来源 —— 大多数业务代码需要的是「执行并拿到结果」, 而不是「管理一个线程对象」

> 小结: 基于线程的编程把「资源管理、负载均衡、错误传播」三件事都压给应用层; 基于任务的编程把这三件事交给库. 除非你需要直接操作原生线程(优先级、affinity), 否则优先用 `std::async`

## 四、注意事项

### 什么时候仍应使用 std::thread

| 场景 | 原因 |
| --- | --- |
| 需要原生线程 API | `native_handle()` 可拿到 pthread / Win32 句柄, 用于优先级与 affinity |
| 需要针对特定平台调优 | 只在单一平台运行时, 手工调参可能优于库的通用策略 |
| 实现库之外的线程技术 | 比如自己实现线程池 |

这三种在应用开发中都不常见

### async 不等于「一定新线程」

默认策略下任务**可能**在调用 `get()` 的线程上执行。如果你需要「必须并发」, 要显式指定 `std::launch::async`, 见 [异步为必须时指定 launch::async](./37-launch-policy.md)

### std::thread 析构会 terminate

joinable 状态的 `std::thread` 析构时会调用 `std::terminate`。必须 `join()` 或 `detach()`, 见 [让 std::thread 在所有路径上可汇合](./38-thread-raii.md)

### 任务函数本身仍要注意线程安全

`std::async` 解决的是「线程管理」, 不是「数据竞争」。多个任务访问共享数据时, 仍需 mutex 或 atomic

### 任务函数按值还是按引用捕获

```cpp
int local = 1;
auto fut = std::async([&local] { return local; });   // 危险: local 可能先消失
```

若 `local` 在任务执行前就销毁, 这就是悬垂引用。异步任务应**按值捕获**, 或确保生命周期覆盖

## 五、练习代码

### 练习代码主题

- 0 - [基于任务 vs 基于线程 — 返回值 / 异常传播 / 共享变量搬运](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/36-task-based/0.cpp)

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
d2x checker task-based
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11(并发库与 `std::async`)
> **后续优化**:
> - **C++17**:标准库算法逐步支持执行策略(`std::execution::par`)
> - **C++20**:`std::jthread` 提供自动 join 与 `stop_token` 协作式取消
> - **C++20**:`std::latch` / `std::barrier` / `std::counting_semaphore` 补齐同步原语
>
> **教学提示**:本课练习以 c++23 编译, 需要链接 pthread(平台默认已处理)

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
