# 进阶练习索引

每节先完成 `0.cpp`，再挑战同一目录中的 `1.cpp`。下表按练习册顺序列出 30 题。先读 `run_case()`，写下预期和理由，再补全代码。验收时尝试改变一个输入，解释为什么会通过或失败。第三列是 `d2x checker` 后的完整练习 ID。

**先做哪题**　类型推导从 01 开始。只想练模板可直接从 07 开始，线程协作从 15 开始，项目异常路径从 23 开始。示例的最低标准写在题目旁，练习工程统一按 C++23 编译。

```bash
d2x checker templates-09-perfect-forwarding-1
mcpp test -p solutions templates/09-perfect-forwarding/1
```

## 语言与标准库

| 题号 | 实验与示例标准 | 检测 ID |
| --- | --- | --- |
| 01 | [一对括号决定能否写回原对象](../cpp11/44-inspect-types.md) · C++11 | `cpp11-44-inspect-types-1` |
| 02 | [两个长度都对，哪个实现多走了三步](../cpp11/46-tag-dispatch.md) · C++11 | `cpp11-46-tag-dispatch-1` |
| 03 | [连接替换失败时保留旧资源](../cpp14/08-make-unique.md) · C++14 | `cpp14-08-make-unique-1` |
| 04 | [参数位置与执行顺序](../cpp14/09-index-sequence.md) · C++14 | `cpp14-09-index-sequence-1` |
| 05 | [零拷贝解析端口号](../cpp17/13-string-view.md) · C++17 | `cpp17-13-string-view-1` |
| 06 | [移动任务参数，保留接收者身份](../cpp17/15-apply-invoke.md) · C++17 | `cpp17-15-apply-invoke-1` |

## 模板推导与实例化

| 题号 | 实验与示例标准 | 检测 ID |
| --- | --- | --- |
| 07 | [只让采样行决定类型](../templates/01-template-deduction.md) · C++11 | `templates-01-template-deduction-1` |
| 08 | [两个偏特化同时匹配时怎么办](../templates/02-specialization.md) · C++11 | `templates-02-specialization-1` |
| 09 | [按优先级读取队列长度](../templates/06-sfinae.md) · C++11 | `templates-06-sfinae-1` |
| 10 | [转发对象并保留访问器的返回类型](../templates/09-perfect-forwarding.md) · C++14 | `templates-09-perfect-forwarding-1` |
| 11 | [重复列中定位第一个匹配项](../templates/11-typelist.md) · C++11 | `templates-11-typelist-1` |
| 12 | [等派生类完整后再读取嵌套类型](../templates/12-crtp.md) · C++14 | `templates-12-crtp-1` |
| 13 | [倒序写回时保护尚未读取的元素](../templates/14-expression-templates.md) · C++14 | `templates-14-expression-templates-1` |
| 14 | [报告第一个超长字段](../templates/17-template-project.md) · C++17 | `templates-17-template-project-1` |

## 并发时序与回收

| 题号 | 实验与示例标准 | 检测 ID |
| --- | --- | --- |
| 15 | [整批入队，失败后原样重试](../concurrency/05-lock-based-queue.md) · C++17 | `concurrency-05-lock-based-queue-1` |
| 16 | [取消排队任务后，谁来兑现 future](../concurrency/08-thread-pool.md) · C++11 | `concurrency-08-thread-pool-1` |
| 17 | [一次 CAS 同时预留执行槽和内存页](../concurrency/13-cas-budget.md) · C++11 | `concurrency-13-cas-budget-1` |
| 18 | [停止请求与分块结果提交](../concurrency/15-cooperative-stop.md) · C++11 | `concurrency-15-cooperative-stop-1` |
| 19 | [两位生产者，谁能读到完整结果](../concurrency/16-memory-orders.md) · C++11 | `concurrency-16-memory-orders-1` |
| 20 | [用四次更新击穿两位版本号](../concurrency/19-aba-reclamation.md) · C++11 | `concurrency-19-aba-reclamation-1` |
| 21 | [两个读者如何共享退休列表](../concurrency/20-hazard-pointers.md) · C++11 | `concurrency-20-hazard-pointers-1` |
| 22 | [队列都空了，为什么还不能退出](../concurrency/21-work-stealing.md) · C++11 | `concurrency-21-work-stealing-1` |

## 项目中的失败与恢复

| 题号 | 实验与示例标准 | 检测 ID |
| --- | --- | --- |
| 23 | [窗口关了，书签还能用吗？](../projects/00-smart-pointer.md) · C++17 | `projects-00-smart-pointer-1` |
| 24 | [第二个回调复制失败时怎么办？](../projects/01-function.md) · C++17 | `projects-01-function-1` |
| 25 | [什么时候能按类型取一列？](../projects/02-tuple.md) · C++17 | `projects-02-tuple-1` |
| 26 | [取消任务时，谁负责唤醒 future？](../projects/03-thread-pool.md) · C++17 | `projects-03-thread-pool-1` |
| 27 | [让失败的覆盖操作保持原顺序](../projects/04-lru-cache.md) · C++17 | `projects-04-lru-cache-1` |
| 28 | [用队列标记实现 flush](../projects/05-async-logger.md) · C++17 | `projects-05-async-logger-1` |
| 29 | [区分排空与取消，保留未送出的消息](../projects/06-messaging.md) · C++17 | `projects-06-messaging-1` |
| 30 | [回复丢失后，怎样重试同一笔请求？](../projects/07-atm.md) · C++17 | `projects-07-atm-1` |
