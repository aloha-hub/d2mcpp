// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/projects/tests/06-messaging/0.cpp
// Exercise/练习: projects | 06-messaging | 消息传递框架 - 类型化通道与关闭协议
// Tips/提示: 移动消息，补全接收谓词、排空条件、关闭广播和访问者转发。
// Docs/文档: https://en.cppreference.com/w/cpp/thread/condition_variable
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/06-messaging.md
// Auto-Checker/自动检测命令: d2x checker projects-06-messaging-0

// 1. 移动消息，补全接收谓词、排空条件、关闭广播和访问者转发。
import std;
import d2x;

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
            queue.push(D2X_YOUR_ANSWER);
        }
        available.notify_one();
        return true;
    }
    std::optional<T> receive() {
        std::unique_lock lock(mutex);
        available.wait(lock, [&] { return D2X_YOUR_ANSWER; });
        if (D2X_YOUR_ANSWER) return std::nullopt;
        std::optional<T> next(std::in_place, std::move(queue.front()));
        queue.pop();
        return next;
    }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        D2X_YOUR_ANSWER;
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
        std::visit(counter, D2X_YOUR_ANSWER);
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

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
