<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./06-messaging.html
[English]: ../en/projects/06-messaging.html

# 消息传递框架 - 类型化通道与关闭协议

从[单消费者信箱](../concurrency/14-mailbox.md)出发，用 C++11 条件变量和 C++17 的 `optional`、`variant` 构造可复用的 `Channel<T>`。业务命令与关闭状态分离，同一个通道实现还能传递下一节的银行请求。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/06-messaging.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/06-messaging/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

把 `Stop` 放进队列只能让取到它的一个消费者退出。多个消费者共享通道时，谁来清点还要送几条停止消息？让关闭成为持久状态，迟到的接收者也能判断是否该退出。

## 一、基础用法和场景

**先写接收契约。**

| 通道 | 队列空 | 队列非空 |
|---|---|---|
| 开放 | 等待 | 取队首 |
| 关闭 | 返回空结果 | 继续取队首 |

**再定义业务协议。** `Channel<Command>` 把可接受的消息限制在 `Add` 和 `Reset`。`std::visit` 在出锁后选择处理函数。移动整个变体把独占资源交给按值接收的处理函数。`Channel<int>` 复用相同的关闭逻辑，无需约定保留值。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <future>
#include <mutex>
#include <optional>
#include <queue>
#include <type_traits>
#include <utility>
#include <variant>
#include <memory>
#include <vector>

template<class T>
class Channel {
    static_assert(std::is_nothrow_move_constructible_v<T>);
    std::mutex mutex;
    std::condition_variable available;
    std::queue<T> queue;
    bool closed = false;
public:
    bool send(T message) {
        {
            std::lock_guard lock(mutex);
            if (closed) return false;
            queue.push(std::move(message));
        }
        available.notify_one();
        return true;
    }
    std::optional<T> receive() {
        std::unique_lock lock(mutex);
        available.wait(lock, [&] { return closed || !queue.empty(); });
        if (queue.empty()) return std::nullopt;
        std::optional<T> next(std::in_place, std::move(queue.front()));
        queue.pop();
        return next;
    }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        available.notify_all();
    }
};

struct Add { std::unique_ptr<int> value; };
struct Reset {};
using Command = std::variant<Add, Reset>;

struct Counter {
    int n = 0;
    void operator()(Add add) { n += *add.value; }
    void operator()(Reset) { n = 0; }
};

bool run_case() {
    Channel<Command> inbox;
    Counter counter;
    std::vector<int> trace;
    auto post = [&](int n) { return inbox.send(Add{std::make_unique<int>(n)}); };
    if (!post(4) || !inbox.send(Reset{}) || !post(7)) return false;
    inbox.close();
    inbox.close();
    if (post(20)) return false;
    while (auto next = inbox.receive()) {
        std::visit(counter, std::move(*next));
        trace.push_back(counter.n);
    }
    if (trace != std::vector<int>{4, 0, 7} || inbox.receive()) return false;

    Channel<int> numbers;
    auto take = [&] { return numbers.receive(); };
    auto first = std::async(std::launch::async, take);
    std::future<std::optional<int>> second;
    try {
        second = std::async(std::launch::async, take);
        numbers.send(42);
    } catch (...) {
        numbers.close();
        throw;
    }
    numbers.close();
    auto a = first.get();
    auto b = second.get();
    return (a == 42 && !b) || (b == 42 && !a);
}

int main() { return !run_case(); }
```

**推演结果**

先送入三条消息再关闭，消费者仍按顺序观察到 4、0、7。第四次发送被拒绝，排空后重复接收立即得到空结果。第二组有两个接收者和一个整数，谁拿到 42 都合法，另一个必须结束。

## 二、真实案例 - MSVC STL `<mutex>`

[mutex · L540-L545](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/mutex#L540-L545) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    template <class _Predicate>
    void wait(unique_lock<mutex>& _Lck, _Predicate _Pred) { // wait for signal and test predicate
        while (!_Pred()) {
            wait(_Lck);
        }
    }
```

带谓词的 `wait` 会循环复查条件。通知可能先于等待，也可能发生虚假唤醒。队列和关闭标志记录事实，线程持有同一把锁时读取它们。

## 三、注意事项

发送按值接收，拒绝时也可能已取走实参。要求消息移动构造不抛异常，且移动和析构时不重入通道。多个消费者按取出次序分配消息，完成处理的先后不受保证。通道无界。销毁前先关闭，再等待所有使用者退出。

## 进阶实验 · 区分排空与取消，保留未送出的消息

把通道缩成只有一个位置，满时发送者也要等待。正常关闭允许接收者取走最后一条消息。用户取消时则丢弃还没取走的消息。这里选择第一次停止生效，后续调用不能改变已经许诺的处理方式。

### 发送者何时交出所有权？

`send(Packet&)` 接受调用者持有的非空独占指针，等待期间调用者不能同时读写它。发送者拿到锁，确认通道仍开放且位置为空，才移动指针。拒绝时调用者可以把同一条消息交给其他通道。已经被接收者取走的消息不受取消影响。

| 状态 | 发送者 | 接收者 |
|---|---|---|
| 开放，空 | 放入 | 等待 |
| 开放，满 | 等待 | 取走 |
| 正常关闭 | 保留实参并返回失败 | 取完最后一条，再返回 drained |
| 已取消 | 保留实参并返回失败 | 返回 cancelled |

取消时先把积压消息移入局部变量，在锁外销毁。两类等待者共用一个条件变量，状态变化后广播，让每个线程重新判断自己的条件。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <future>
#include <memory>
#include <mutex>
#include <utility>
#include <variant>

enum class Stop { drained, cancelled };
using Packet = std::unique_ptr<int>;
using Result = std::variant<Packet, Stop>;

class Slot {
    enum class State { open, closed, cancelled };
    State state = State::open;
    std::mutex mutex;
    std::condition_variable changed;
    Packet pending;
public:
    bool send(Packet& p) {
        if (!p) return false;
        std::unique_lock lock(mutex);
        changed.wait(lock, [&] { return !pending || state != State::open; });
        if (state != State::open) return false;
        pending = std::move(p);
        lock.unlock();
        changed.notify_all();
        return true;
    }

    Result receive() {
        std::unique_lock lock(mutex);
        changed.wait(lock, [&] { return pending || state != State::open; });
        if (!pending)
            return state == State::cancelled ? Stop::cancelled : Stop::drained;
        auto p = std::move(pending);
        lock.unlock();
        changed.notify_all();
        return Result{std::move(p)};
    }

    void stop(Stop how) {
        Packet discard;
        {
            std::lock_guard lock(mutex);
            if (state != State::open) return;  // first stop wins
            if (how == Stop::cancelled) {
                state = State::cancelled;
                discard = std::move(pending);
            } else {
                state = State::closed;
            }
        }
        changed.notify_all();
    }
};

bool run_case() {
    Slot normal;
    auto a = std::make_unique<int>(1);
    if (!normal.send(a) || a) return false;
    normal.stop(Stop::drained);
    normal.stop(Stop::cancelled);
    auto value = std::get<Packet>(normal.receive());
    if (!value || *value != 1 || std::get<Stop>(normal.receive()) != Stop::drained)
        return false;

    Slot full;
    auto b = std::make_unique<int>(2), c = std::make_unique<int>(3);
    if (!full.send(b) || b) return false;
    auto sender = std::async(std::launch::async, [&] { return full.send(c); });
    full.stop(Stop::cancelled);
    if (sender.get() || !c || *c != 3) return false;
    if (std::get<Stop>(full.receive()) != Stop::cancelled) return false;

    Slot empty;
    auto receiver = std::async(std::launch::async, [&] { return empty.receive(); });
    empty.stop(Stop::cancelled);
    empty.stop(Stop::drained);
    return std::get<Stop>(receiver.get()) == Stop::cancelled
        && !empty.send(c) && c && *c == 3;
}

int main() { return !run_case(); }
```

**两个调度次序都要成立。** 满槽中已经有 2，且无人接收，所以发送 3 绝不可能成功。发送线程可能先等待再被唤醒，也可能在取消以后才第一次检查谓词。两条路径都应保留 3。主线程等 `sender.get()` 返回以后再读指针，避免和发送者并发访问。

最后一组把槽留空，改让接收者等待。这里没有用休眠假设另一个线程已经阻塞，因此测试只约束可观察结果。试着在纸上删去任一谓词中的停止条件，就会发现一次广播也无法让该线程通过下一轮检查。

## 四、练习代码

- 0 - [移动消息，补全接收谓词、排空条件、关闭广播和访问者转发。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/06-messaging/0.cpp)
- 1 - [让收发双方都能观察停止状态，只在发送成功时移动所有权，取消时移走积压消息。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/06-messaging/1.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/06-messaging/0.cpp`

```bash
d2x checker projects-06-messaging-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

Anthony Williams 的《C++ 并发编程实战》附录 C 从 ATM 示例展开消息传递框架。这里用 C++17 的封闭消息集合简化分派。到[下一节](./07-atm.md)为每条请求加上一条独立回复路径。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
