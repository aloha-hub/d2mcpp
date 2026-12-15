<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./39-future-dtor.html
[English]: ../en/cpp11/39-future-dtor.html

# 关注不同线程句柄的析构行为 - future 的析构

`std::thread` 和 `std::future` 都是「线程句柄」的某种形式, 但它们的析构行为**完全不同**: `thread` 会 terminate, 而 `future` **永远不会** terminate —— 有时它会静默地 block

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/future/~future) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/39-future-dtor.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/src/cpp11/tests/39-future-dtor/0.cpp) |  |

**先理解共享状态**

任务的结果不能存在 `promise` 里(promise 是被调方的局部对象, 任务结束就销毁), 也不能存在 `future` 里(`future` 可以被 `share()` 分裂成多个, 且结果类型可能只能移动)。

所以结果存放在第三方位置 —— **共享状态(shared state)**:

```
被调方 ──写──> 共享状态 <──读── 调用方
 (promise)                (future)
```

共享状态通常是堆上对象, 但标准未规定其具体实现。**future 的析构行为取决于共享状态**

## 一、析构的两条规则

### 正常行为: 只销毁自身

绝大多数情况下, `future` 析构就是销毁自己的成员数据(并把共享状态的引用计数减一)。**不 join, 不 detach**

### 例外行为: 隐式 join

只有**同时满足三个条件**才会 block:

| 条件 | 说明 |
| --- | --- |
| 1. 共享状态由 `std::async` 创建 | `packaged_task` / `promise` 创建的不算 |
| 2. 启动策略是 `std::launch::async` | 运行时选的或显式指定的都算 |
| 3. 它是该共享状态的**最后一个** future 引用 | `shared_future` 有多份时不算 |

三者全中时, 析构会在异步任务完成前阻塞 —— 等价于对底层线程做了隐式 join

### 为什么标准这样设计

委员会面临三个选项:

| 方案 | 问题 |
| --- | --- |
| 隐式 detach | 与 `thread` 的问题一样: 线程可能访问已销毁对象 |
| 强制 terminate | 太激进, 而 `future` 是常用的返回值容器 |
| **隐式 join** | 妥协方案 |

最终选了隐式 join。所以有句流传的说法「futures from `std::async` block in their destructors」—— 但更准确的说法是: **只有在上述三个条件同时满足时才会 block**

## 二、实践影响

### 无法从 API 判断会不会 block

标准**没有提供**任何接口来查询「这个 future 的共享状态是否来自 `std::async`」。于是给定一个 `std::future`, 你无法确定它的析构会不会阻塞

```cpp
void consume(std::future<int> f) {
    // f 析构时会不会 block? 无法预知
}
```

这意味着**容器里放 future 是危险的**:

```cpp
std::vector<std::future<int>> futures;
for (...) {
    futures.push_back(std::async(std::launch::async, work));
}
futures.clear();      // 这里可能逐个 block!
```

### packaged_task 的 future 不会 block

一个确定的例外: 用 `std::packaged_task` 创建的共享状态, 析构**绝不会** block:

```cpp
std::packaged_task<int()> pt(compute);
auto fut = pt.get_future();       // 共享状态来自 packaged_task

std::thread t(std::move(pt));
// ... 
t.join();
fut.get();                        // 取结果
```

因为条件 1 不满足。而且此时线程的 join 已经由你显式处理(或由 `ThreadRAII` 处理), 所以也不存在「线程没人管」的问题

### 这个例外为什么有用

它把「线程生命周期管理」和「结果获取」两件事**解耦**了:

- 谁创建线程, 谁负责 join(用 `ThreadRAII` 等)
- `future` 只负责取结果, 析构不会带来意外的阻塞

## 三、真实案例 - STL 中的共享状态

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/future`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future));`_Associated_state` 等为库内部类型, 阅读时可忽略

### future 内部持有一个指向共享状态的指针

```cpp
// MSVC STL · stl/inc/future (有删节)
void reset() { // reset to newly constructed state
    _MyStateManagerType& _State_mgr = _MyPromise._Get_state_for_set();
    _MyStateType& _MyState          = *static_cast<_MyStateType*>(_State_mgr._Ptr());
```

这段代码展示了共享状态的实现方式: 它通过一个**指针**访问(`_State_mgr._Ptr()`), 说明共享状态是独立于 future 对象存在的堆对象. 这正是「future 析构只销毁自身成员、共享状态靠引用计数」的实现基础

### share() 转移的是共享状态的所有权

`std::future::share()` 把共享状态的所有权转移给 `shared_future`。之后:

- 原 `future` 变为 invalid
- `shared_future` 可以被复制多份, 每份都引用同一个共享状态
- 因为存在多份, 析构时不再是「最后一个引用」, 所以不会 block

这也解释了为什么 `shared_future::get()` 可以被多次调用 —— 它不消耗共享状态, 只是读取

> 小结: `future` 的析构默认是「无害的」, 唯一例外来自 `std::async` + `launch::async` + 最后一个引用. 由于无法查询这些条件, 结论是: **不要把 async 的 future 长期存放在容器里**, 或者干脆在存之前先 `wait`/`get`

## 四、注意事项

### get() 之后 future 失效

```cpp
auto fut = std::async(std::launch::async, work);
work_result = fut.get();
fut.valid();      // false —— 共享状态已被取走
```

### get() 只能调用一次

对 `std::future` 重复调 `get()` 会抛 `std::future_error`。需要多次取结果就用 `shared_future`

### 显式 wait 可以避免隐式 block

如果担心析构阻塞, 提前 `wait()`:

```cpp
auto fut = std::async(std::launch::async, work);
fut.wait();       // 现在就等它完成
// fut 析构时不再 block
```

### 不要在临界区里析构 future

```cpp
{
    std::lock_guard<std::mutex> lock(m);
    auto fut = std::async(std::launch::async, work);
}   // 持锁状态下析构 → 阻塞 → 死锁风险
```

隐式 join 期间一直持有锁, 如果那个任务需要同一把锁, 就死锁了

### jthread 时代的新选择

C++20 的 `std::jthread` 让线程管理更简单, 但 `std::async` 的 future 析构语义**没有改变**。这个坑仍然存在

## 五、练习代码

### 练习代码主题

- 0 - [future 析构 — packaged_task 不 block / shared_future 多引用 / valid 状态](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/39-future-dtor/0.cpp)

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
d2x checker future-dtor
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11(`future` / `shared_future` / `promise` / `packaged_task`)
> **后续优化**:
> - **C++17**:`shared_future` 的一些重载完善
> - **C++20**:`std::jthread` 缓解了线程管理, 但 future 析构语义未变
> - **C++26**:`std::execution`(sender/receiver)提供新的异步模型
>
> **教学提示**:本课与 [异步为必须时指定 launch::async](./37-launch-policy.md) 紧密相关 —— 那两个条件之一就是启动策略

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
