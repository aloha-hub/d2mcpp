# 共享数据、锁与不变量

[English](../en/concurrency/02-shared-data.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 3 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 3 章的重点是维护共享数据的整体不变量。两个余额各自采用原子变量，也不能让“扣款并入账”自动成为一次不可分割的事务。

## 一把锁保护什么

示例要求每次转账同时保护两个账户，保持总余额不变。两个方向的转账可能同时发生，若都先锁来源账户再锁目标账户，就可能相互等待。`std::lock` 以避免死锁的算法获得两把锁；两个 unique_lock 随后负责异常/返回路径上的解锁。C++17 可用 `std::scoped_lock` 简化同一模式。

同一账户必须提前处理，否则把同一非递归互斥量交给多锁操作会违反前提。金额域限定为正数，示例的小额数据不会触发整数溢出；真实金额计算必须另行检查边界。

## 接口也是同步协议

`Account` 为演示暴露字段，实际类应封装余额和锁，所有并发访问都遵守同一个锁协议。下面只在 join 后直接检查余额，此时没有其他访问者。持锁期间不应调用任意用户回调，避免重入、锁顺序逆转和把内部引用泄漏到锁外。

读取占多数时可以评估 C++14 `shared_timed_mutex` 或 C++17 `shared_mutex`，但共享锁不保证更快，也没有通用公平性保证。`const` 不会自动让成员函数线程安全；缓存更新仍需同步。一次性初始化可用 `call_once` 或线程安全的函数局部静态初始化。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <thread>

struct Account {
    std::mutex mutex;
    int balance;
    explicit Account(int value) : balance(value) {}
};

bool transfer(Account& from, Account& to, int amount) {
    if (&from == &to || amount <= 0) return false;
    std::unique_lock<std::mutex> a(from.mutex, std::defer_lock);
    std::unique_lock<std::mutex> b(to.mutex, std::defer_lock);
    std::lock(a, b);
    if (from.balance < amount) return false;
    from.balance -= amount;
    to.balance += amount;
    return true;
}

bool run_case() {
    Account a(1000), b(1000);
    std::thread worker([&] {
        for (int i = 0; i < 500; ++i) transfer(a, b, 1);
    });
    for (int i = 0; i < 500; ++i) transfer(b, a, 1);
    worker.join();
    return a.balance == 1000 && b.balance == 1000 &&
           !transfer(a, a, 1) && !transfer(a, b, 1001) &&
           a.balance + b.balance == 2000;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/02-shared-data/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 02-shared-data
d2x checker concurrency-02-shared-data-0
mcpp test -p solutions concurrency/02-shared-data
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
