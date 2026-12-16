# 模板学习路线与两书对照

[专题指南](./labs.md) · [模板编程 18 节](../templates/00-template-basics.md) · [综合项目](../projects/00-smart-pointer.md)

想知道 `T&&` 为什么有时绑定左值，从第一站开始。想给异步任务传一组参数，可以从第四站读起。编号取自练习目录，例如 14·09 表示 `src/cpp14/tests/09-index-sequence/`。练习统一按 C++23 构建，文章的可运行例子按标注的最低标准阅读。

**目录与标准**  为了保留练习进度，章节编号沿用原位置。[显式布尔转换](../cpp17/11-explicit-bool.md) 从 C++11 可用，[数字分隔符](../cpp17/10-numeric-literals.md) 从 C++14 可用。[移动语义](../cpp11/05-move-semantics.md) 中的同类型纯右值实验对照 C++14 和 C++17。

## 模板的五个问题

| 问题 | 顺序 | 动手验证 |
| --- | --- | --- |
| 什么会被推导 | [11·19](../cpp11/19-template-basics.md) → [11·24](../cpp11/24-template-type-deduction.md) → [11·44](../cpp11/44-inspect-types.md) | 对数组各做一次按值传递和按引用传递，断言长度信息是否保留 |
| 编译器何时认识名字 | [11·14](../cpp11/14-type-alias.md) → [11·45](../cpp11/45-dependent-names.md) → [11·21](../cpp11/21-sfinae.md) | 删除 typename，判断错误发生在解析还是替换阶段 |
| 哪个实现能被调用 | [11·25](../cpp11/25-universal-reference-overload.md) → [11·46](../cpp11/46-tag-dispatch.md) → [17·14](../cpp17/14-detection.md) → [17·01](../cpp17/01-if-constexpr.md) | 给只有非常量 size 的类型加 const 重载，观察分支变化 |
| 如何把参数包存下再展开 | [11·15](../cpp11/15-variadic-templates.md) → [14·09](../cpp14/09-index-sequence.md) → [17·05](../cpp17/05-fold-expressions.md) → [17·15](../cpp17/15-apply-invoke.md) | 先取第 2、0 列，再用全部列调用函数，检查接收对象地址 |
| 如何保留所有权和值类别 | [11·20](../cpp11/20-perfect-forwarding.md) → [14·03](../cpp14/03-lambda-init-capture.md) → [14·07](../cpp14/07-decltype-auto-forward.md) → [并发·08](../concurrency/08-thread-pool.md) | 把独占资源移动进任务，说明哪个对象在任务执行前必须存活 |

**综合练习**  把 [17·16](../cpp17/16-variant.md) 的命令交给 [并发·14](../concurrency/14-mailbox.md) 的信箱，为每条扣款命令增加一个单独的回复通道。先用 [并发·12](../concurrency/12-shared-future.md) 的规则决定结果是否允许重复读取，再考虑关闭协议。若回复携带不可复制的 promise，队列的入队和出队都需要移动，处理函数也不能复制消息。

验收时先入账 8，依次请求扣除 10 和 3。两条请求的结果应分别为拒绝和成功，最终余额为 5。关闭后新请求要立即得到拒绝，已经接受的请求都要有最终答复。再用 [并发·10](../concurrency/10-testing-debugging.md) 的办法固定事件顺序，避免用休眠猜测调度。

## 如何使用页码

以下是中文参考文件内的起始页，按文件第一页为 1 计数。对应关系表示相关主题或延伸实验。课程示例独立编写，C++17 的库接口是课程扩展。项目中的并发 00-10 沿用第 2 版顺序，陈晓伟译本的第 10 章请直接看并发 10。

## Scott Meyers · Effective Modern C++

中文合订译稿，共 202 页。先按条款定位，再点击右列回到课程。

| 条款 | 起始页 | 阅读问题 | 课程 |
| --- | --- | --- | --- |
| 1 | 4 | 推导形参时保留了什么 | [11·24](../cpp11/24-template-type-deduction.md) |
| 2 | 10 | 花括号如何改变推导 | [11·00](../cpp11/00-auto-and-decltype.md) |
| 3 | 14 | 返回值何时保留引用 | [14·01](../cpp14/01-decltype-auto.md) |
| 4 | 19 | 用断言验证类型 | [11·44](../cpp11/44-inspect-types.md) |
| 5 | 23 | 避免手写错误的元素类型 | [11·00](../cpp11/00-auto-and-decltype.md) |
| 6 | 27 | 何时应显式取得值 | [11·42](../cpp11/42-auto-proxy-types.md) |
| 7 | 31 | 列表构造的优先级 | [11·28](../cpp11/28-list-init-pitfalls.md) |
| 8 | 38 | 空指针如何通过转发 | [11·12](../cpp11/12-nullptr.md) |
| 9 | 41 | 别名模板简化类型 | [11·14](../cpp11/14-type-alias.md) |
| 10 | 45 | 枚举名的作用域 | [11·06](../cpp11/06-scoped-enums.md) |
| 11 | 51 | 禁止不希望的调用 | [11·01](../cpp11/01-default-and-delete.md) |
| 12 | 55 | 编译期发现重写错误 | [11·02](../cpp11/02-final-and-override.md) |
| 13 | 60 | 只读查找与插入位置 | [11·29](../cpp11/29-const-iterator.md) |
| 14 | 63 | 移动操作的异常承诺 | [11·23](../cpp11/23-range-for-and-noexcept.md) |
| 15 | 67 | 从单表达式到循环 | [14·06](../cpp14/06-relaxed-constexpr.md) |
| 16 | 71 | 只读接口中的缓存同步 | [11·43](../cpp11/43-const-thread-safe.md) |
| 17 | 75 | 声明析构对移动的影响 | [11·26](../cpp11/26-special-member-generation.md) |
| 18 | 79 | 转交独占资源 | [11·27](../cpp11/27-smart-pointers.md) |
| 19 | 84 | 共享同一个控制块 | [11·27](../cpp11/27-smart-pointers.md) |
| 20 | 90 | 观察者如何安全取得对象 | [11·27](../cpp11/27-smart-pointers.md) |
| 21 | 93 | 工厂与列表构造 | [14·08](../cpp14/08-make-unique.md) |
| 22 | 99 | 分离编译与不完整类型 | [11·27](../cpp11/27-smart-pointers.md) |
| 23 | 106 | 移动与转发的目的 | [11·20](../cpp11/20-perfect-forwarding.md) |
| 24 | 112 | 何时才是转发引用 | [11·24](../cpp11/24-template-type-deduction.md) |
| 25 | 117 | 何时保留调用方的值类别 | [11·20](../cpp11/20-perfect-forwarding.md) |
| 26 | 122 | 转发重载为何抢先 | [11·25](../cpp11/25-universal-reference-overload.md) |
| 27 | 126 | 分类再分派 | [11·46](../cpp11/46-tag-dispatch.md) |
| 28 | 134 | 把引用折叠写成断言 | [11·44](../cpp11/44-inspect-types.md) |
| 29 | 138 | 移动的实际成本 | [11·30](../cpp11/30-move-assumptions.md) |
| 30 | 140 | 花括号与位域的转发限制 | [11·31](../cpp11/31-forwarding-failures.md) |
| 31 | 146 | 捕获的对象能活多久 | [11·32](../cpp11/32-default-capture.md) |
| 32 | 153 | 把独占资源移入闭包 | [14·03](../cpp14/03-lambda-init-capture.md) |
| 33 | 157 | 泛型参数的原始类别 | [14·07](../cpp14/07-decltype-auto-forward.md) |
| 34 | 160 | 闭包与参数绑定 | [11·33](../cpp11/33-lambda-vs-bind.md) |
| 35 | 166 | 任务结果由谁持有 | [11·36](../cpp11/36-task-based.md) |
| 36 | 169 | 延迟执行与异步执行 | [11·37](../cpp11/37-launch-policy.md) |
| 37 | 172 | 所有路径上安置线程 | [11·38](../cpp11/38-thread-raii.md) |
| 38 | 177 | 最后一个句柄何时等待 | [11·39](../cpp11/39-future-dtor.md) |
| 39 | 180 | 单次事件与多个读者 | [并发·12](../concurrency/12-shared-future.md) |
| 40 | 185 | 原子性与设备访问 | [11·41](../cpp11/41-atomic-vs-volatile.md) |
| 41 | 190 | 按值传入的代价 | [11·34](../cpp11/34-pass-by-value.md) |
| 42 | 197 | 就地构造的重载风险 | [11·35](../cpp11/35-emplace.md) |

## Anthony Williams · C++ Concurrency in Action

陈晓伟译本，共 527 页。附录 B、D 是接口对照与查阅材料，对应列给出练习入口。第 7 章配套批次回收和单读者危险指针实验，第 9 章配套双队列工作窃取与通用线程池。附录 C 配套单账户 ATM 教学项目。

| 章 | 起始页 | 阅读问题 | 课程 |
| --- | --- | --- | --- |
| 1 | 10 | 并行前先建立顺序基线 | [并发·00](../concurrency/00-overview.md) |
| 2 | 22 | 线程所有权与异常路径 | [并发·01](../concurrency/01-thread-management.md) |
| 3 | 40 | 锁、不变量与初始化重试 | [并发·02](../concurrency/02-shared-data.md) · [并发·11](../concurrency/11-call-once.md) · [14·10](../cpp14/10-shared-lock.md) |
| 4 | 71 | 谓词、共享结果与消息 | [并发·03](../concurrency/03-synchronization.md) · [并发·12](../concurrency/12-shared-future.md) · [并发·14](../concurrency/14-mailbox.md) |
| 5 | 109 | 发布普通数据与原子预算 | [并发·04](../concurrency/04-memory-model.md) · [并发·13](../concurrency/13-cas-budget.md) · [六种内存序](../concurrency/16-memory-orders.md) |
| 6 | 153 | 有界队列与背压 | [并发·05](../concurrency/05-lock-based-queue.md) · [LRU](../projects/04-lru-cache.md) |
| 7 | 186 | 槽位复用与比较交换 | [并发·06](../concurrency/06-lock-free-spsc.md) · [并发·13](../concurrency/13-cas-budget.md) · [栈](../concurrency/17-lock-free-stack.md) · [队列](../concurrency/18-lock-free-queue.md) · [ABA](../concurrency/19-aba-reclamation.md) · [HP](../concurrency/20-hazard-pointers.md) |
| 8 | 231 | 局部结果与分块 | [并发·07](../concurrency/07-concurrent-design.md) · [排序](../concurrency/22-parallel-sort.md) · [查找](../concurrency/23-parallel-find.md) |
| 9 | 277 | 排空与取消的选择 | [并发·08](../concurrency/08-thread-pool.md) · [并发·15](../concurrency/15-cooperative-stop.md) · [工作窃取](../concurrency/21-work-stealing.md) · [线程池](../projects/03-thread-pool.md) |
| 10 | 304 | 确定性复现逻辑竞争 | [并发·10](../concurrency/10-testing-debugging.md) · [TSan](../concurrency/24-thread-sanitizer.md) |
| A | 317 | 移动、参数包和转发 | [11·05](../cpp11/05-move-semantics.md) · [11·15](../cpp11/15-variadic-templates.md) · [11·20](../cpp11/20-perfect-forwarding.md) |
| B | 344 | 按所有权与等待语义比较接口 | [并发·01](../concurrency/01-thread-management.md) · [并发·03](../concurrency/03-synchronization.md) |
| C | 346 | 信箱中的命令与回复 | [并发·14](../concurrency/14-mailbox.md) · [17·16](../cpp17/16-variant.md) · [消息](../projects/06-messaging.md) · [ATM](../projects/07-atm.md) |
| D | 365 | 通过等待和原子示例查接口 | [并发·03](../concurrency/03-synchronization.md) · [并发·04](../concurrency/04-memory-model.md) |
