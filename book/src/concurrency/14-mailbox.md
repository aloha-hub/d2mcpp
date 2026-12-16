<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./14-mailbox.html
[English]: ../en/concurrency/14-mailbox.html

# 单消费者信箱 - 消息与状态机

并发书第 4 章和附录 C 用消息驱动 ATM。这里把协议缩小到三条命令，用 C++17 的 `variant` 编码，把账户状态交给唯一消费者。锁只保护信箱。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/14-mailbox.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/14-mailbox/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

锁住一次查询再锁住一次扣款，会把决策拆开。发送“请求扣款”之后，让同一个消费者决定接受还是拒绝，余额就无需跨线程暴露。

## 一、基础用法和场景

发送者在锁内入队。停止消息与关闭标志在同一个临界区提交，后来的请求会被拒绝。消费者在锁内复制并移除队首，离开锁后才处理业务。这里限定单消费者、正的小额输入和可表示的总额。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <future>
#include <mutex>
#include <queue>
#include <variant>

struct Credit { int n; };
struct Debit { int n; };
struct Stop {};
using Message = std::variant<Credit, Debit, Stop>;

class Mailbox {
    std::mutex m;
    std::condition_variable cv;
    std::queue<Message> messages;
    bool closed = false;

    bool ready_locked() const { return !messages.empty(); }
public:
    bool pending() {
        std::lock_guard<std::mutex> lock(m);
        return ready_locked();
    }

    bool send(Message msg) {
        {
            std::lock_guard<std::mutex> lock(m);
            if (closed) return false;
            messages.push(msg);
            closed = std::holds_alternative<Stop>(msg);
        }
        cv.notify_one();
        return true;
    }

    Message receive() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [&] { return ready_locked(); });
        auto next = messages.front();
        messages.pop();
        return next;
    }
};

int process(Mailbox& box) {
    int balance = 0;
    for (;;) {
        auto msg = box.receive();
        if (auto p = std::get_if<Credit>(&msg)) balance += p->n;
        else if (auto q = std::get_if<Debit>(&msg)) {
            if (balance >= q->n) balance -= q->n;
        } else return balance;
    }
}

bool run_case() {
    Mailbox box;
    if (box.pending() || !box.send(Credit{8}) || !box.pending()) return false;
    if (!std::holds_alternative<Credit>(box.receive()) || box.pending())
        return false;
    box.send(Credit{8});
    box.send(Debit{10});
    box.send(Debit{3});
    box.send(Stop{});
    auto result = std::async(std::launch::async, [&] { return process(box); });
    return !box.send(Credit{1}) && result.get() == 5 && !box.pending();
}

int main() { return !run_case(); }
```

**验收**　先在单线程中检查空队列、开门有消息、取出后再次为空三种状态。`pending()` 与等待使用同一谓词，只有第一次取走消息通过后才开始异步场景。多线程环境下快照可能立即过期，不要先查询再决定是否接收。

**推演结果**

刻意先发完再启动消费者，检验早到的通知。余额依次为 8、8、5。第二条命令因不足而被拒绝。遇到 Stop 才返回，因此此前已接受的命令都会处理，后续发送失败。

## 二、真实案例 - MSVC STL `<queue>`

[queue · L119-L125](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/queue#L119-L125) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    void push(const value_type& _Val) {
        c.push_back(_Val);
    }

    void push(value_type&& _Val) {
        c.push_back(_STD move(_Val));
    }
```

`queue::push` 将操作转给底层容器。把 `front`、复制和 `pop` 放在同一个临界区，才能把三个动作当作一次接收。

## 三、注意事项

一个 Stop 只能终止一个消费者。这个无界信箱还依赖发送者成功投递 Stop。生产环境要处理分配失败、异常关闭、负数和溢出。需要背压时参考[有界队列](./05-lock-based-queue.md)，用独立关闭标志唤醒所有等待者。

## 四、练习代码

- 0 - [识别停止消息，使用队列非空作为等待谓词。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/14-mailbox/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/14-mailbox/0.cpp`

```bash
d2x checker concurrency-14-mailbox-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对照 [variant 访问者](../cpp17/16-variant.md)。扩展题是给每次取款附带回复通道，让发送者能区分“成功入队”和“成功扣款”。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
