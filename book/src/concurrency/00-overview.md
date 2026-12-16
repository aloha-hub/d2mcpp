# 学习路线与第一个并发程序

[English](../en/concurrency/00-overview.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 1 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

并发关注多个任务的组织和交互；并行关注多个执行单元同时工作。单核也能并发，多线程也未必更快。先建立顺序基线，再决定哪些任务值得拆分。

本模块以 Anthony Williams《C++ Concurrency in Action, Second Edition》的 11 章为知识主线，参考王高飞译本。讲解和练习为本项目重新编写，以原书章号标明阅读位置。原书主要覆盖 C++11/14/17；并发技术规范中的 `future::then`、`when_all`、实验性执行器不能直接当作 C++17/20/23 的标准接口使用。C++20 的 `jthread`、停止令牌等在适用章节单独说明。

## 两个版本怎么对读

00-10 的“原书”沿用第 2 版章节号。另一本陈晓伟译本共 527 页，第 10 章是测试，对应本模块 10。并行算法 09 是第 2 版专题。见[两书对照](../base/reading-map.md)。

| 进阶练习 | 陈晓伟译本 | 核心问题 |
| --- | --- | --- |
| [11 一次成功](./11-call-once.md) | 第 3 章 | 第一次初始化抛出异常后谁重试 |
| [12 共享结果](./12-shared-future.md) | 第 4 章 | 晚到的读者如何得到结果 |
| [13 条件扣减](./13-cas-budget.md) | 第 5、7 章 | 失败后怎样更新预期 |
| [14 信箱](./14-mailbox.md) | 第 4 章、附录 C | 为什么只让一个线程修改余额 |
| [15 协作取消](./15-cooperative-stop.md) | 第 9 章 | 请求和等待谁先发生 |

## 学习顺序与第 2 版对应

| 本模块 | 原书章节 | 动手目标 |
| --- | --- | --- |
| 00 学习路线 | 第 1 章 | 启动线程，在 join 后读取结果 |
| 01 线程管理 | 第 2 章 | 引用参数、所有权与异常路径等待 |
| 02 共享数据 | 第 3 章 | 用锁维护余额不变量，避免交叉锁死锁 |
| 03 同步操作 | 第 4 章 | 带谓词等待、期限与异常传递 |
| 04 内存模型 | 第 5 章 | release/acquire 发布普通数据 |
| 05 基于锁的容器 | 第 6 章 | 有界队列、背压与关闭协议 |
| 06 无锁入门 | 第 7 章 | SPSC 环形队列与槽位复用 |
| 07 并发设计 | 第 8 章 | 分块、局部归约与任务预算 |
| 08 线程池 | 第 9 章 | 有限工作线程、future 与排空退出 |
| 09 并行算法 | 第 10 章 | 执行策略边界与归约的运算要求 |
| 10 测试调试 | 第 11 章 | 确定性复现逻辑竞争与工具边界 |

先修知识：lambda、引用与生命周期、移动语义、RAII、异常和基本容器。先完成 00–03 的线程与锁基础，再学习 04–06 的内存模型和并发容器；04 是 06 的前置条件。每章都有可运行示例和一道填空练习，答案单独放在 `solutions/tests/concurrency/`。

## 进阶路线与项目

16-20 从[六种内存序](./16-memory-orders.md)走到[危险指针](./20-hazard-pointers.md)，比较延后到批次末尾回收与运行时扫描。21-24 从[工作窃取](./21-work-stealing.md)走到 [ThreadSanitizer 实验](./24-thread-sanitizer.md)。学完 08 可以先实践[通用线程池](../projects/03-thread-pool.md)，学完 14 可以直接接着做[消息通道](../projects/06-messaging.md)与 [ATM](../projects/07-atm.md)。

## 从 join 建立第一条同步关系

下面的 `result` 无需改成原子变量：工作线程写入后，主线程等到 `join()` 成功返回才读取。线程完成与成功的 join 返回建立同步关系。把读取移到 join 前面，就可能形成数据竞争。

`hardware_concurrency()` 只是提示，允许返回 0。示例为 0 提供下限；真实应用还要考虑容器 CPU 配额、内存、阻塞比例和任务粒度，不能把提示当成固定的最佳线程数。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <thread>
#include <algorithm>

bool run_case() {
    int result = 0;
    std::thread worker([&result] { result = 42; });
    worker.join();
    const unsigned hint = std::thread::hardware_concurrency();
    const unsigned budget = std::max(1u, hint);
    return result == 42 && budget >= 1;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/00-overview/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 00-overview
d2x checker concurrency-00-overview-0
mcpp test -p solutions concurrency/00-overview
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
