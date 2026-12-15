<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./40-promise-future.html
[English]: ../en/cpp11/40-promise-future.html

# 用 void future 做一次性事件通信

一个任务需要通知另一个异步任务「某件事已经发生了」, 是很常见的需求。四种方案各有代价, **`std::promise<void>` + `std::future<void>`** 在「单次事件」这个场景下是最干净的选择

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/promise) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/40-promise-future.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/src/cpp11/tests/40-promise-future/0.cpp) |  |

**四种方案对比**

| 方案 | 需要 mutex | 会丢通知 | 真正阻塞 | 备注 |
| --- | --- | --- | --- | --- |
| 条件变量 | 是 | **是** | 是 | 还需防虚假唤醒 |
| 轮询 flag | 否 | 否 | **否** | 空转烧 CPU |
| 条件变量 + flag | 是 | 否 | 是 | 逻辑绕 |
| **promise / future** | **否** | **否** | **是** | 有堆分配开销 |

## 一、三个逐步改进的方案

### 方案一: 条件变量(有问题)

```cpp
std::condition_variable cv;
std::mutex m;

// 检测任务
cv.notify_one();          // 通知

// 反应任务
{
    std::unique_lock<std::mutex> lk(m);
    cv.wait(lk);          // 等待 —— 正确吗?
}
```

三个问题:

1. **需要一把多余的 mutex**: 如果两个任务并未真正共享数据, 这把锁纯属「为了用条件变量而用」
2. **会丢通知**: 若检测任务在反应任务 `wait` **之前**就 `notify`, 通知丢失, 反应任务永久挂起
3. **虚假唤醒**: 条件变量可能在没有通知的情况下醒来

第 3 点可以靠带判据的 `wait` 解决:

```cpp
cv.wait(lk, [] { return event_occurred(); });
```

但第 2 点解决不了 —— 它需要反应任务「先等上」, 而这正是一个时序约束

### 方案二: 轮询 flag

```cpp
std::atomic<bool> flag{false};

// 检测任务
flag = true;

// 反应任务
while (!flag) { }        // 自旋
```

解决了丢通知与虚假唤醒, 也不需要 mutex。但代价很大:

- 反应任务**没有真正阻塞**, 一直占用一个硬件线程
- 期间不断产生上下文切换
- CPU 无法进入省电状态

### 方案三: 条件变量 + flag

组合两者的优点, 是常见做法:

```cpp
std::condition_variable cv;
std::mutex m;
bool flag = false;       // 有 mutex 保护, 不需要 atomic

// 检测任务
{
    std::lock_guard<std::mutex> g(m);
    flag = true;         // 第 1 步
}
cv.notify_one();         // 第 2 步

// 反应任务
{
    std::unique_lock<std::mutex> lk(m);
    cv.wait(lk, [] { return flag; });
}
```

这样能工作, 但逻辑很绕: 检测任务先设 flag 再 notify; 反应任务被唤醒后还要**检查 flag**; 而且仍然需要那把多余的 mutex

### 方案四: promise / future(推荐)

关键洞察: `promise` / `future` 是一条**通信信道**, 并不限于「调用-被调用」场景。任何「从程序一处把信息传到另一处」都可以用它

这里传的信息是「事件发生了」—— 没有数据, 所以用 `void`:

```cpp
std::promise<void> p;

// 检测任务
p.set_value();                       // 写入信号

// 反应任务
p.get_future().wait();               // 阻塞等待信号
```

优点:

- **不需要 mutex**
- **不丢通知**: 先 `set_value` 后 `wait` 也能正常返回
- **真正阻塞**: 不消耗 CPU
- **不受虚假唤醒影响**: 那不是 future 的机制

## 二、通知多个线程

`std::future` 只能被一个消费者使用。要通知多个线程, 用 `share()` 得到 `shared_future`:

```cpp
std::promise<void> p;
auto sf = p.get_future().share();      // shared_future<void>

std::vector<std::thread> workers;
for (int i = 0; i < 3; ++i) {
    workers.emplace_back([sf] {        // 按值捕获副本
        sf.wait();                     // 每个线程等同一个事件
        react();
    });
}

p.set_value();                          // 一次性唤醒全部
for (auto& t : workers) { t.join(); }
```

**关键点**: 每个线程必须持有**自己的 `shared_future` 副本**(通过按值捕获 `sf`)。因为这些副本共同引用同一个共享状态, 所以都能收到同一个信号

## 三、真实案例 - STL 中的 promise 与 future

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/future`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future));`_Associated_state` 等为库内部类型, 阅读时可忽略

### promise 的核心: 往共享状态里写值

```cpp
// MSVC STL · stl/inc/future (有删节)
class promise { // class that defines the producer side
public:
    promise() : _MyPromise(_Make_mstate<_Ty>(nullptr, nullptr)) {}
```

`promise` 的构造就是在**创建共享状态**(`_Make_mstate`)。于是:

- `promise` 是信道的**写端**
- `future` 是信道的**读端**
- 共享状态是中间那块堆内存

这也是为什么 promise/future 方案有堆分配开销 —— 共享状态是动态分配的

### shared_future 的复制语义

`shared_future` 可以被复制, 每份都指向同一共享状态。这使「一对多通知」成为可能, 同时也解释了为什么它的 `get()` 可以被反复调用(不消耗共享状态)

> 小结: 一次性事件通信首选 `promise<void>` + `future<void>`. 它没有条件变量的丢通知与多余锁, 也没有轮询的 CPU 浪费; 代价只是一次堆分配, 以及「只能用一次」的限制

## 四、注意事项

### promise 只能设置一次

```cpp
std::promise<int> p;
p.set_value(1);
// p.set_value(2);    // 抛 std::future_error
```

如果需要重复通知, 条件变量才是正确工具

### 销毁未设置的 promise 会传递异常

若 `promise` 在未 `set_value` 的情况下被销毁, 关联的 `future` 会得到一个 `std::future_error`(broken promise)。这可以作为一种「任务失败」的信号

### 用 set_exception 传递错误

```cpp
try {
    p.set_value(compute());
} catch (...) {
    p.set_exception(std::current_exception());
}
```

### 异常路径导致死锁的经典场景

```cpp
std::thread t([&p] {
    p.get_future().wait();
    react();
});
// ... 这里若抛异常, p.set_value() 永远不会执行 ...
t.join();      // 永远等不到
```

这需要额外的保护(照看所有路径都 `set_value`, 或用 `ThreadRAII` + `set_exception`)。这也是本章方案唯一的工程复杂度来源

### 一次性的限制

`promise` / `future` 用一次就废, 想「反复通知」必须每次新建一对。这在高频事件场景下不合适 —— 那时条件变量更合适

## 五、练习代码

### 练习代码主题

- 0 - [promise / future — 单线程通知 / 不丢通知 / 一对多 share](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/40-promise-future/0.cpp)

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
d2x checker promise-future
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11
> **后续优化**:
> - **C++20**:`std::latch` / `std::barrier` 提供更直接的同步原语(计数到零唤醒)
> - **C++20**:`std::atomic<T>::wait` / `notify_one` 提供了另一条轻量等待路径
> - **C++26**:`std::execution` 的 sender/receiver 模型
>
> **教学提示**:本课练习以 c++23 编译; 若目标平台支持 C++20, `std::latch` 是「一次性事件」的更直接选择

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
