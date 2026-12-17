# 专题与综合项目指南

[30 道进阶练习与检测命令](./advanced.md)

语言章节按标准解释一项能力如何工作。专题把几项能力放进同一个问题。第一次学模板，从[样本批次](../templates/00-template-basics.md)开始。想排查线程池丢任务，直接从[线程池关闭](../concurrency/08-thread-pool.md)开始，记录每个已接收任务的最终去向。

## 模板编程 · 18 节

| 学习阶段 | 先做的题 | 可以独立回答的问题 |
| --- | --- | --- |
| 00-04 类型和参数包 | [推导数组长度](../templates/01-template-deduction.md)、[变参模板](../templates/04-variadic-templates.md) | 按值传递数组会丢失什么信息？空参数包如何处理？ |
| 05-09 重载与约束 | [类型萃取](../templates/05-type-traits.md)、[限制构造](../templates/07-enable-if.md)、[转发](../templates/09-perfect-forwarding.md) | 怎样让不适用的构造函数退出候选集？ |
| 10-13 编译期结构 | [类型列表](../templates/11-typelist.md)、[CRTP](../templates/12-crtp.md)、[策略类](../templates/13-policy-based-design.md) | 哪些变化可以用不同类型表达？由谁拥有对象？ |
| 14-17 组合设计 | [表达式模板](../templates/14-expression-templates.md)、[检测惯用法](../templates/15-detection-idiom.md)、[报表生成器](../templates/17-template-project.md) | 哪些错误在编译期拒绝？哪些需要在运行时报告？ |

```bash
d2x checker templates-00-template-basics-0
mcpp test -p solutions templates/
```

## 并发进阶 · 从可见性到退出

先画出一条线程写、另一条线程读的路径，标注同步点。再在图上写出每个对象最后一次使用和允许回收的时刻。

- **16-20**　[内存序](../concurrency/16-memory-orders.md) → [栈](../concurrency/17-lock-free-stack.md) → [队列](../concurrency/18-lock-free-queue.md) → [ABA](../concurrency/19-aba-reclamation.md) → [危险指针](../concurrency/20-hazard-pointers.md)。先观察批次结束再回收的实现，再对照单读者快照如何提前回收未被保护的旧值。
- **21-24**　[工作窃取](../concurrency/21-work-stealing.md) → [归并排序](../concurrency/22-parallel-sort.md) → [并行查找](../concurrency/23-parallel-find.md) → [TSan 实验](../concurrency/24-thread-sanitizer.md)。验证任务没有遗漏或重复、并行结果与顺序结果一致，再检查线程交错。

## 综合项目 · 8 个独立入口

| 项目 | 建议先修 | 验收时改变一个条件 |
| --- | --- | --- |
| [00 智能指针](../projects/00-smart-pointer.md) | 移动构造与析构 | 复制之后移动，再释放最后一个拥有者，确认只析构一次 |
| [01 Function](../projects/01-function.md) | 类型擦除、虚函数 | 调用空对象，再比较两个可变闭包的内部状态 |
| [02 Tuple](../projects/02-tuple.md) | 参数包和引用折叠 | 放入同类型的两列，修改其中一列后读取另一列 |
| [03 通用线程池](../projects/03-thread-pool.md) | future、apply | 提交移动参数和抛异常的任务，检查关闭前已接收的结果 |
| [04 并发 LRU](../projects/04-lru-cache.md) | 共享锁与迭代器 | 比较 peek 和 get 对下一个淘汰键的影响 |
| [05 异步日志](../projects/05-async-logger.md) | 队列、背压 | 让输出端抛异常，确认结束时能取得原因 |
| [06 消息通道](../projects/06-messaging.md) | 所有权和条件变量 | 发送只能移动的对象，再关闭并排空 |
| [07 ATM 状态机](../projects/07-atm.md) | variant、promise | 取消后直接请求取款，确认会话失效且余额不变 |

```bash
d2x checker projects-03-thread-pool-0
mcpp test -p solutions projects/
```

**从题目到答案**　以线程池为例，先编辑 `src/projects/tests/03-thread-pool/0.cpp`。编译通过后，对照失败的检查点修正行为，最后删除 `d2x::wait()`。参考实现位于 `solutions/tests/projects/03-thread-pool/0.cpp`。英文版题目位于 `src/en/projects/tests/`。所有课程练习都按 C++23 构建，书中示例单独标明适用标准。

[两本参考书页码对照](./reading-map.md) · [版本速查](./language-rules.md) · [环境准备](./chapter_1.md)
