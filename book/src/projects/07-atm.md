<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./07-atm.html
[English]: ../en/projects/07-atm.html

# ATM 状态机 - 请求、回复与取消

Anthony Williams 的《C++ 并发编程实战》第 4 章与附录 C 用 ATM 说明消息传递。这个独立练习复用[类型化通道](./06-messaging.md)，用 C++17 的 `variant` 分派事件，C++11 的 `promise/future` 把回复送回对应请求。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/promise) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/07-atm.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/07-atm/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

成功入队后银行仍可能拒绝取款。终端只拥有会话状态，银行线程独占余额，在一个处理步骤里检查并扣款。一次性回复让终端拿到本次请求的决定。

## 一、基础用法和场景

**从输入到回复。** 测试脚本向输入通道投递事件。主线程运行终端状态机，银行线程处理验证或扣款。每次先取出 future，再把带 promise 的请求移入银行通道。发送失败就返回离线，发送成功才等回复。

| 当前状态 | 输入与结果 | 下一状态 |
|---|---|---|
| 空闲 | 插卡 | 等待验证 |
| 等待验证 | 验证成功 | 可取款 |
| 等待验证 | 验证失败或离线 | 空闲 |
| 可取款 | 金额不合法或余额不足 | 可取款 |
| 可取款 | 扣款成功或离线 | 空闲 |
| 非空闲 | 取消 | 空闲 |

其他组合返回 `invalid` 且状态不变。先按表写出期望回复，再对照 `accept` 各重载。为使本页能单独运行，开头保留了上节完整的通道代码。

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

struct Card {};
struct Pin { int digits; };
struct Withdraw { int amount; };
struct Cancel {};
using Input = std::variant<Card, Pin, Withdraw, Cancel>;
using Operation = std::variant<Pin, Withdraw>;
enum class Reply { invalid, enter_pin, ready, wrong_pin, paid, refused, cancelled, offline };

struct Request {
    Operation action;
    std::promise<Reply> reply;
};
using Bank = Channel<Request>;

int serve(Bank& inbox) {
    int balance = 50;
    while (auto request = inbox.receive()) {
        Reply result;
        if (auto pin = std::get_if<Pin>(&request->action)) {
            result = pin->digits == 1234 ? Reply::ready : Reply::wrong_pin;
        } else {
            int n = std::get<Withdraw>(request->action).amount;
            if (n > 0 && n <= balance) {
                balance -= n;
                result = Reply::paid;
            } else {
                result = Reply::refused;
            }
        }
        request->reply.set_value(result);
    }
    return balance;
}

class Atm {
    enum class State { idle, pin, ready };
    State state = State::idle;
    Bank& bank;

    Reply ask(Operation op) {
        Request request{op, {}};
        auto answer = request.reply.get_future();
        if (!bank.send(std::move(request))) return Reply::offline;
        return answer.get();
    }
    Reply accept(Card) {
        if (state != State::idle) return Reply::invalid;
        state = State::pin;
        return Reply::enter_pin;
    }
    Reply accept(Pin pin) {
        if (state != State::pin) return Reply::invalid;
        auto reply = ask(pin);
        state = reply == Reply::ready ? State::ready : State::idle;
        return reply;
    }
    Reply accept(Withdraw w) {
        if (state != State::ready) return Reply::invalid;
        auto reply = ask(w);
        if (reply != Reply::refused) state = State::idle;
        return reply;
    }
    Reply accept(Cancel) {
        if (state == State::idle) return Reply::invalid;
        state = State::idle;
        return Reply::cancelled;
    }
public:
    explicit Atm(Bank& b) : bank(b) {}
    Reply handle(Input event) {
        return std::visit([this](auto e) { return accept(e); }, event);
    }
};

bool run_case() {
    Channel<Input> keys;
    for (Input event : std::vector<Input>{
             Withdraw{1}, Card{}, Pin{0}, Withdraw{1},
             Card{}, Pin{1234}, Cancel{}, Withdraw{1},
             Card{}, Pin{1234}, Withdraw{-1}, Withdraw{60}, Withdraw{20},
             Withdraw{1}, Card{}, Pin{1234}, Withdraw{30}}) {
        if (!keys.send(event)) return false;
    }
    keys.close();

    Bank bank;
    Atm atm(bank);
    auto worker = std::async(std::launch::async, [&] { return serve(bank); });
    std::vector<Reply> log;
    try {
        while (auto event = keys.receive()) log.push_back(atm.handle(*event));
    } catch (...) {
        bank.close();
        throw;
    }
    bank.close();
    int balance = worker.get();
    using R = Reply;
    return log == std::vector<R>{
               R::invalid, R::enter_pin, R::wrong_pin, R::invalid,
               R::enter_pin, R::ready, R::cancelled, R::invalid,
               R::enter_pin, R::ready, R::refused, R::refused, R::paid,
               R::invalid, R::enter_pin, R::ready, R::paid}
        && balance == 0 && !keys.send(Card{})
        && atm.handle(Card{}) == R::enter_pin && atm.handle(Pin{1234}) == R::offline;
}

int main() { return !run_case(); }
```

**推演结果**

初始余额 50。未验证、输错、取消后再取款均无效。验证通过后，负数和 60 都遭拒绝，随后取 20 成功，会话结束。再次验证后正好取完余下的 30。先排空输入再关闭银行，等待线程返回余额 0。最后一次验证确认离线路径无需等待。

## 二、真实案例 - MSVC STL `<future>`

[future · L1081-L1087](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future#L1081-L1087) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    _NODISCARD_GET_FUTURE future<_Ty> get_future() {
        return future<_Ty>(_From_raw_state_tag{}, _MyPromise._Get_state_for_future());
    }

    void set_value(const _Ty& _Val) {
        _MyPromise._Get_state_for_set()._Set_value(_Val, false);
    }
```

`get_future` 和 `set_value` 访问同一共享状态。请求的 promise 随消息移动，终端保留 future，所以每个回复都能找到自己的等待者。

## 三、注意事项

这是单账户教学模拟，固定口令和本地会话只用于演示状态迁移。银行信任唯一终端，`paid` 只表示模拟扣款。一次最多一个请求在途，等待回复期间无法取消。未实现超时、持久化、重复请求去重或出钞失败补偿。

## 进阶实验 · 回复丢失后，怎样重试同一笔请求？

终端提交取款 20，银行已经扣款，终端却没有读到回复。再次发送时，两种身份需要分开。每次投递都要创建新的 `promise`，因为它只能完成一次。同一笔业务的 `(终端, 编号)` 则必须保持不变，让银行识别它已经处理过这笔请求。这里仍采用单账户模型，所有操作都由银行顺序执行。

### 先预测历史回执，再核对当前余额

| 请求 | 返回内容 | 当前余额 | 记录数 |
|---|---|---:|---:|
| 终端 1，编号 7，取 20 | 成功，回执被丢弃 | 30 | 1 |
| 终端 1，编号 8，取 40 | 拒绝，余额 30 | 30 | 2 |
| 终端 2，编号 7，取 10 | 成功，余额 20 | 20 | 3 |
| 终端 1，编号 7，改取 25 | 编号冲突，不返回余额 | 20 | 3 |
| 终端 1，编号 7，重试取 20 | 成功，原余额 30 | 20 | 3 |
| 终端 1，编号 8，重试取 40 | 拒绝，原余额 30 | 20 | 3 |

接回上面的银行循环时，先给取款消息加上终端号和请求号，将取款回复改为 `Receipt`，再由银行调用 `process`。为了确定地模拟丢失回复，这里用同步的 `send` 代替传输，并在第一次调用后直接丢掉 future。注意第三行，另一台终端可以独立分配编号 7。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <future>
#include <map>
#include <optional>
#include <utility>

enum class Decision { paid, refused, conflict };
struct Receipt {
    Decision decision;
    std::optional<int> balance_after;
};
struct Withdrawal { int terminal, number, amount; };

class Ledger {
    using Key = std::pair<int, int>;
    struct Record { int amount; Receipt receipt; };
    std::map<Key, Record> history;
    int balance = 50;
public:
    Receipt process(Withdrawal w) {
        Key id{w.terminal, w.number};
        auto found = history.find(id);
        if (found != history.end()) {
            const auto& past = found->second;
            if (past.amount != w.amount)
                return {Decision::conflict, std::nullopt};
            return past.receipt;
        }

        bool ok = w.amount > 0 && w.amount <= balance;
        int next = ok ? balance - w.amount : balance;
        Receipt answer{ok ? Decision::paid : Decision::refused, next};
        history.emplace(id, Record{w.amount, answer});  // may allocate
        balance = next;  // commit only after recording the decision
        return answer;
    }
    int current() const { return balance; }
    std::size_t records() const { return history.size(); }
};

bool run_case() {
    Ledger bank;
    auto send = [&](Withdrawal w) {
        std::promise<Receipt> reply;  // fresh on every attempt
        auto result = reply.get_future();
        reply.set_value(bank.process(w));
        return result;
    };
    auto expect = [&](Withdrawal w, Decision d, std::optional<int> after) {
        auto receipt = send(w).get();
        return receipt.decision == d && receipt.balance_after == after;
    };
    using D = Decision;
    (void)send({1, 7, 20});  // discard the first reply
    if (bank.current() != 30 || bank.records() != 1) return false;
    if (!expect({1, 8, 40}, D::refused, 30)) return false;
    if (!expect({2, 7, 10}, D::paid, 20)) return false;
    if (!expect({1, 7, 25}, D::conflict, std::nullopt)) return false;
    if (!expect({1, 7, 20}, D::paid, 30)) return false;
    if (!expect({1, 8, 40}, D::refused, 30)) return false;
    if (bank.current() != 20 || bank.records() != 3) return false;
    if (!expect({1, 9, -1}, D::refused, 20)) return false;
    if (!expect({1, 10, 20}, D::paid, 0)) return false;
    return expect({1, 10, 20}, D::paid, 0)
        && bank.current() == 0 && bank.records() == 5;
}

int main() { return !run_case(); }
```

**把查重放在余额判断之前。** 命中后先核对原金额。若不一致就返回冲突，保留原记录。金额一致直接返回上次的回执，包括当时的余额和拒绝结果。试着用当前余额重新生成回执，第五行就会从 30 变成 20。最后一笔取完余额再重试，还能检出先检查余额导致的误拒绝。

第一次处理时先计算新余额，再插入记录，最后给整数余额赋值。若分配记录失败，扣款尚未发生。这个顺序依赖单线程处理，记录只保留在内存中且会持续增长。进程重启、过早清理旧记录或真实出钞设备的重复动作，都超出了这段模拟能保证的范围。

## 四、练习代码

- 0 - [补齐金额检查、回复交付、认证迁移、取款前置条件和取消复位。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/07-atm/0.cpp)
- 1 - [用终端与请求编号共同查重，检查金额冲突，重放原回执并避免重复扣款。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/07-atm/1.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/07-atm/0.cpp`

```bash
d2x checker projects-07-atm-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对照 [promise 与 future](../cpp11/40-promise-future.md)。扩展题是将回复也做成事件，引入等待回复状态和关联编号，测试取消后迟到的验证结果不会解锁新会话。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
