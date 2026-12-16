<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./37-launch-policy.html
[English]: ../en/cpp11/37-launch-policy.html

# 异步为必须时指定 std::launch::async

> 系统学习并发请进入[并发编程实战](../concurrency/00-overview.md)，按线程、同步、内存模型、容器和线程池的顺序练习。

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`std::async` 的**默认启动策略**是 `async | deferred` —— 既可以异步执行, 也可以推迟执行. 这个灵活性带来了几个隐蔽的陷阱, 其中最容易踩的是**等待循环永远不结束**

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/async) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/37-launch-policy.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/37-launch-policy/0.cpp) |  |

**两种策略**

| 策略 | 含义 |
| --- | --- |
| `std::launch::async` | 必须在**不同线程**上执行 |
| `std::launch::deferred` | 推迟执行, 直到 `get()` / `wait()` 被调用时才**同步**执行 |

下面两种调用等价, 都是默认策略:

```cpp
auto fut1 = std::async(f);
auto fut2 = std::async(std::launch::async | std::launch::deferred, f);
```

## 一、默认策略带来的不确定性

对 `auto fut = std::async(f);` 这一行, 有以下四件事**无法确定**:

1. `f` 是否与调用线程并发执行
2. `f` 是否在调用 `get`/`wait` 的那个线程上执行
3. `f` 是否**会被执行**(若没人调 `get`/`wait`, deferred 任务永不执行)
4. 若 `f` 访问线程局部存储(TLS), 访问的是哪个线程的 TLS

## 二、最危险的后果: wait_for 循环永不结束

```cpp
void f() { std::this_thread::sleep_for(1s); }

auto fut = std::async(f);

while (fut.wait_for(100ms) != std::future_status::ready) {
    // 等 f 执行完…… 但这可能永远不会结束!
}
```

如果 `f` 被安排为 **deferred**:

- `f` 不会自己开始执行
- `wait_for` 立刻返回 `std::future_status::deferred`
- 循环条件永远为真 → **死循环**
- 而且 `f` 永远不执行, 因为代码一直在循环里, 从未调用 `get`

**这个 bug 特别难发现**: 机器空闲时很可能走 `async` 分支, 一切正常; 只有系统负载高、线程池资源紧张时, 才倾向 deferred, 于是 bug 在压力测试或线上才暴露

### 正确的写法

先检查是否 deferred, 再进入等待循环:

<!-- cpp-check: std=c++14 headers=future,chrono mode=run -->
```cpp
using namespace std::chrono_literals;
void f() {}
int main() {
auto fut = std::async(f);

if (fut.wait_for(0s) == std::future_status::deferred) {
    // 推迟执行: 用 get() 同步地把它跑起来
    fut.get();
} else {
    // 非 deferred: 可以安全地用超时循环等待
    while (fut.wait_for(100ms) != std::future_status::ready) {
        // 做别的事
    }
}

}
```

注意这里用 `wait_for(0s)` 只是**探测状态**, 不期望真的等待

## 三、什么时候可以放心用默认策略

必须**全部满足**这四条:

| 条件 | 含义 |
| --- | --- |
| 任务不需要与 `get`/`wait` 的线程并发 | 同步执行也可以接受 |
| 不读写线程局部变量 | 否则无法预知访问哪个线程的 TLS |
| 一定能保证会调用 `get`/`wait` | 否则任务可能永不执行 |
| 若用 `wait_for`/`wait_until`, 已处理 deferred 状态 | 否则可能死循环 |

任何一条不满足, 就**显式指定** `std::launch::async`:

```cpp
auto fut = std::async(std::launch::async, f);
```

## 四、封装一个「一定异步」的工具

如果需要在多处使用「保证异步」的语义, 可以封装一层:

```cpp
// C++14
template<typename F, typename... Ts>
auto really_async(F&& f, Ts&&... params) {
    return std::async(std::launch::async,
                      std::forward<F>(f),
                      std::forward<Ts>(params)...);
}
```

C++11 里还要显式写出返回类型:

```cpp
template<typename F, typename... Ts>
std::future<typename std::result_of<F(Ts...)>::type>
really_async(F&& f, Ts&&... params) {
    return std::async(std::launch::async,
                      std::forward<F>(f),
                      std::forward<Ts>(params)...);
}
```

## 五、真实案例 - STL 中的 async 实现

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/future`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/future))

### std::async 的返回类型说明了「共享状态」的存在

```cpp
// MSVC STL · stl/inc/future (有删节)
_EXPORT_STD template <class _Fty, class... _ArgTypes>
_NODISCARD future<_Invoke_result_t<decay_t<_Fty>, decay_t<_ArgTypes>...>> async(
    launch _Policy, _Fty&& _Fnarg, _ArgTypes&&... _Args) {
```

关键在返回值: `future<...>`. `std::async` 不返回线程, 而是返回一个**将来取值**的句柄 —— 这正体现了「任务」抽象: 你关心的是结果, 不是线程

### 默认策略是如何表达的

`launch` 是一个枚举位掩码类型, 默认参数是 `launch::async | launch::deferred`。因为它是**位或**组合, 所以「两个策略都允许」这件事在类型层面就写清楚了 —— 也提醒读者: 除非你显式收窄, 否则两个都有可能

> 小结: `std::async` 的默认策略是「给库最大自由度」, 代价是给调用方最大不确定性. 需要并发保证时, 显式写 `std::launch::async`

## 六、注意事项

### deferred 的一个「好处」

如果任务结果最终没被需要, deferred 让它**完全不执行** —— 这是一种惰性求值优化。但这要求你能接受「任务可能不执行」

### wait() 也会触发 deferred 执行

不只是 `get()`, `wait()` 也会让 deferred 任务同步跑起来。但 `wait_for` / `wait_until` **不会**

### 不要用 wait_for 判断「还在跑」

```cpp
if (fut.valid() && fut.wait_for(0s) == std::future_status::timeout) {
    // 任务正在运行 —— 但这个判断在 deferred 下不成立
}
```

`deferred` 和 `timeout` 是两种不同状态, 必须分别处理。get() 后 future 会失效，后续查询前还需确认 valid()；上面的短路条件避免对失效状态调用 wait_for。

### 线程局部存储的混乱

```cpp
thread_local int tls = 0;

auto fut = std::async([&] {
    tls = 1;              // 改的是哪个线程的 tls?
});
```

在默认策略下, 可能是新线程的, 也可能是调用线程的。需要确定的 TLS 语义时必须用 `launch::async`

### C++20 的 jthread 不改这一点

`std::jthread` 解决的是「自动 join」和「协作式取消」, 与 `std::async` 的启动策略无关

## 七、练习代码

### 练习代码主题

- 0 - [启动策略 — async 与 deferred 的状态差异 / 先判 deferred 再等待](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/37-launch-policy/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker launch-policy
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:C++11
> **后续优化**:
> - **C++17**:执行策略(`std::execution::par` 等)进入算法库, 是另一套机制
> - **C++20**:`std::jthread` 提供自动化生命周期管理
> - **C++20**:`std::stop_token` 协作式取消
>
> **教学提示**:本课练习以 c++23 编译; `deferred` 的语义自 C++11 起未变

## 八、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
