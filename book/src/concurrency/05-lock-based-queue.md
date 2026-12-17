# 有界队列、背压与关闭协议

[English](../en/concurrency/05-lock-based-queue.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 6 章 · 示例最低标准 C++17，课程练习统一使用 C++23。

原书第 6 章强调：并发容器首先要定义操作语义、异常路径和不变量。本章把队列具体化为容量固定、允许多个生产者/消费者调用的整数队列。

## 契约先于实现

| 操作 | 开放状态 | 关闭状态 |
| --- | --- | --- |
| push | 满时等待空位 | 返回 false，不再接收 |
| pop | 空时等待元素 | 先排空已有元素，再返回 nullopt |
| close | 设置关闭状态并唤醒所有等待者 | 重复调用无副作用 |

容量必须大于零。容量限制给生产者施加背压，避免任务无限积压。`items_.size() <= capacity_`、关闭后不再入队、每个元素至多出队一次，是同一互斥量下的不变量。

## 把检查与取出放进同一个操作

不要先调用 empty 再调用 pop：两次加锁之间可能有其他消费者先取走最后一个元素。示例的 pop 将等待、读取、移除作为同一个受保护操作，返回值持有独立数据，不泄漏容器内部引用。

关闭要唤醒两组等待者：空队列上的消费者和满队列上的生产者。只通知 readable 会让生产者永远等不到退出机会。析构本身不负责取消其他线程；拥有者应先 close，再 join 所有使用者，最后销毁队列。

为缩小异常分析范围，元素固定为 int。入队分配失败时解锁并唤醒另一个生产者，避免有空位却无人继续尝试。推广到泛型类型时，要分析分配失败、移动/复制抛异常，以及失败后是否需额外唤醒其他等待者，不能直接把 int 替换成 T 就宣称具有同样的异常保证。单锁版本也不承诺公平性。

## 可运行示例

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <condition_variable>
#include <mutex>
#include <deque>
#include <optional>
#include <stdexcept>
#include <thread>

class BoundedQueue {
    std::mutex mutex_;
    std::condition_variable readable_, writable_;
    std::deque<int> items_;
    const std::size_t capacity_;
    bool closed_ = false;
public:
    explicit BoundedQueue(std::size_t capacity) : capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("zero capacity");
    }
    bool push(int value) {
        std::unique_lock<std::mutex> lock(mutex_);
        writable_.wait(lock, [this] { return closed_ || items_.size() < capacity_; });
        if (closed_) return false;
        try {
            items_.push_back(value);
        } catch (...) {
            lock.unlock();
            writable_.notify_one(); // let another producer use the available slot
            throw;
        }
        lock.unlock();
        readable_.notify_one();
        return true;
    }
    std::optional<int> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        readable_.wait(lock, [this] { return closed_ || !items_.empty(); });
        if (items_.empty()) return std::nullopt;
        const int value = items_.front();
        items_.pop_front();
        lock.unlock();
        writable_.notify_one();
        return value;
    }
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        readable_.notify_all();
        writable_.notify_all();
    }
};

bool run_case() {
    bool rejected_zero = false;
    try { BoundedQueue invalid(0); }
    catch (const std::invalid_argument&) { rejected_zero = true; }
    BoundedQueue queue(1);
    int sum = 0, count = 0;
    std::thread consumer([&] {
        while (auto value = queue.pop()) { sum += *value; ++count; }
    });
    try {
        for (int i = 1; i <= 100; ++i) queue.push(i);
    } catch (...) {
        queue.close();
        consumer.join();
        throw;
    }
    queue.close();
    queue.close(); // idempotent
    consumer.join();
    BoundedQueue drain(2);
    drain.push(7);
    drain.push(9);
    drain.close();
    return rejected_zero && sum == 5050 && count == 100 && !queue.push(101) &&
           !queue.pop() && drain.pop() == 7 && drain.pop() == 9 && !drain.pop();
}

int main() { return !run_case(); }
```

## 进阶实验 · 整批入队，失败后原样重试

日志系统把一条记录的头和正文放在同一个批次里。逐条调用 `push` 会给其他生产者插队的机会，关闭还可能让半条记录留在队中。现在约定 `offer` 在拿到锁后立即判定，成功时整批转移所有权，失败时调用者保留全部节点。`try_pop` 返回空只表示当时没有元素。

| 步骤 | 生产者 A 先拿锁的轨迹 | 队列（容量 3） |
| --- | --- | --- |
| 1 | 已有一项，A 提交 1、2 | 0, 1, 2 |
| 2 | B 提交 3、4，空间为零 | 0, 1, 2 |
| 3 | 消费者取走 0，B 再试仍缺一个空位 | 1, 2 |
| 4 | 消费者取走 1，B 整批接到尾部 | 2, 3, 4 |

动手前先给失败分类。关闭优先于其他检查。开放时空批次和超过总容量的批次永远不会成功，只有暂时缺空间才值得稍后重试。用容量减已用空间，再和批量比较，可以避开无符号加法溢出。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <future>
#include <list>
#include <mutex>
#include <optional>

enum class Admission { accepted, invalid, full, closed };

class BatchQueue {
    std::mutex mutex_;
    std::list<int> items_;
    const std::size_t limit_ = 3;
    bool closed_ = false;
public:
    Admission offer(std::list<int>& batch) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) return Admission::closed;
        if (batch.empty() || batch.size() > limit_) return Admission::invalid;
        if (batch.size() > limit_ - items_.size()) return Admission::full;
        items_.splice(items_.end(), batch);
        return Admission::accepted;
    }

    std::optional<int> try_pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (items_.empty()) return std::nullopt;
        int value = items_.front();
        items_.pop_front();
        return value;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
    }
};

bool run_case() {
    using A = Admission;
    BatchQueue q;
    std::list<int> empty, big{1, 2, 3, 4}, first{0}, a{1, 2}, b{3, 4};
    if (q.offer(empty) != A::invalid || q.offer(big) != A::invalid ||
        big != std::list<int>{1, 2, 3, 4} || q.offer(first) != A::accepted ||
        !first.empty()) return false;

    auto other = std::async(std::launch::async, [&] { return q.offer(a); });
    auto right = q.offer(b);
    auto left = other.get();
    const bool a_won = left == A::accepted;
    if ((a_won ? right : left) != A::full || (!a_won && right != A::accepted))
        return false;
    auto& retry = a_won ? b : a;
    int win = a_won ? 1 : 3, lose = a_won ? 3 : 1;
    if (!(a_won ? a : b).empty() || retry != std::list<int>{lose, lose + 1})
        return false;

    if (q.try_pop() != 0 || q.offer(retry) != A::full ||
        q.try_pop() != win || q.offer(retry) != A::accepted ||
        !retry.empty()) return false;
    q.close();
    return q.offer(big) == A::closed && q.try_pop() == win + 1 &&
           q.try_pop() == lose && q.try_pop() == lose + 1 && !q.try_pop();
}

int main() { return !run_case(); }
```

**检查所有权。** 两个请求都想用掉最后两个位置，锁内的 `splice` 决定谁成功。测试在 `get()` 后才查看 A 的链表，并按胜者选择期望值。若两个请求都失败，先查恰好装满时用了哪个比较符。若重试后顺序颠倒，检查拼接位置和重试前保留的节点。

两个链表都用默认分配器，整表拼接无需逐个分配或移动元素。改用有状态的分配器时要先保证两者相等。调用期间生产者须独占自己的批次。若改回条件变量等待，不同批次需要的空位不同，只唤醒一个装不下的大批次可能让可执行的小批次一直沉睡。

## 动手练习

- 0 - [实现有界队列，在关闭时唤醒等待者并排空已有元素。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/05-lock-based-queue/0.cpp)
- 1 - [区分无效批次和暂时满队，成功时把全部节点接到队尾。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/05-lock-based-queue/1.cpp)

依次补全两个练习中的 `D2X_YOUR_ANSWER`，每题通过检查后删除该题的 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 05-lock-based-queue
d2x checker concurrency-05-lock-based-queue-0
mcpp test -p solutions concurrency/05-lock-based-queue
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
