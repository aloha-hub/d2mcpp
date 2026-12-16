# 线程管理与生命周期

[English](../en/concurrency/01-thread-management.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 2 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 2 章讨论启动、传参、连接/分离和线程所有权。本章把问题集中到一个约束：借用对象必须活到工作线程最后一次访问之后。

## 句柄状态和参数传递

`joinable()` 表示对象关联着一个线程，并不表示线程仍在执行。线程函数已经返回但还没有 join/detach 时，对象仍然 joinable；它的析构会调用 `std::terminate()`。

线程构造会在调用线程中保存参数的衰变副本；以值方式保存并不意味着深拷贝指针指向的对象。传入 `std::ref` 才明确表达引用语义，且不会延长被引用对象的生命周期。移动 `std::thread` 会转移所有权；向仍 joinable 的 thread 移动赋值会终止程序。

## 异常路径也要等待

下面的所有者在离开作用域时等待线程，故意抛出的异常验证清理路径。`result` 声明在所有者外面，销毁顺序保证等待完成后才销毁数据。线程仅写数据，不让异常逃出线程入口。

这个简化所有者不可复制、不可移动，也不提供 detach。前提是由其他线程销毁它，且工作能够结束；自我 join、持有工作线程所需的锁再 join 都是错误设计。若线程入口可能抛异常，应捕获并通过 `exception_ptr` 或 future 传回，外层 try/catch 捕获不到另一线程逃逸的异常。

C++20 可优先考虑 `std::jthread`：析构先请求停止再 join。停止是协作式的，任务不观察 stop_token 就不会被强制中断；普通 `condition_variable::wait` 也不会因为请求停止自动醒来。

## 生命周期检查

对每个引用捕获写出“谁拥有对象、何时销毁、谁等待线程”。detach 只让句柄失去关联，不会延长引用对象生命周期，也不会解决退出协议。需要独立后台任务时必须另外设计所有权和完成通知。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <thread>
#include <functional>
#include <stdexcept>
#include <utility>

class JoiningThread {
    std::thread thread_;
public:
    explicit JoiningThread(std::thread thread) : thread_(std::move(thread)) {}
    ~JoiningThread() {
        if (thread_.joinable()) thread_.join();
    }
    JoiningThread(const JoiningThread&) = delete;
    JoiningThread& operator=(const JoiningThread&) = delete;
};

void write_result(int& result) { result = 42; }

bool run_case() {
    int result = 0; // outlives the joining owner
    try {
        JoiningThread owner(std::thread(write_result, std::ref(result)));
        throw std::runtime_error("leave scope");
    } catch (const std::runtime_error&) {}
    return result == 42;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/01-thread-management/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 01-thread-management
d2x checker concurrency-01-thread-management-0
mcpp test -p solutions concurrency/01-thread-management
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
