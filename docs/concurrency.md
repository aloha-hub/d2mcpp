# 并发模块维护说明

[中文入口](../book/src/concurrency/00-overview.md) · [English](../book/en/src/concurrency/00-overview.md)

模块以 Anthony Williams《C++ Concurrency in Action, Second Edition》为知识主线，阅读参考为用户提供的王高飞译本《C++并发编程实战第2版》。原书作者、译者及译本身份均来自该文档。项目重新编写讲解与示例，PDF 不随课程分发。

## 两个译本与新增实验

原模块 00-10 保留第 2 版的章节对应。新增 11-15 参考陈晓伟译本（527 页）的第 3、4、5、7、9 章与附录 C，见[双书对照](../book/src/base/reading-map.md)。这本译本第 10 章是测试调试，与下面的第 2 版第 11 章同题。两套页码不能混用。

## 第 2 版目录与参考位置

以下页码按提供的 PDF 文件从第一页起计数，不是其他出版版本的印刷页码。该译本共 341 页、11 章，未包含原书附录。

| 模块 | 原书 | PDF 起始页 | 本次实现范围 |
| --- | --- | --- | --- |
| 00-overview | 1 | 2 | 路线、join 与顺序基线 |
| 01-thread-management | 2 | 14 | 引用参数、RAII 等待、线程入口异常 |
| 02-shared-data | 3 | 33 | 多锁转账、不变量与接口粒度 |
| 03-synchronization | 4 | 66 | 条件谓词、固定期限、future 异常 |
| 04-memory-model | 5 | 117 | 一次性发布、relaxed 的边界 |
| 05-lock-based-queue | 6 | 165 | 有界整数队列、背压、关闭排空 |
| 06-lock-free-spsc | 7 | 197 | 固定存储 SPSC，双向发布与复用 |
| 07-concurrent-design | 8 | 244 | 商余分块、局部归约、有限任务预算 |
| 08-thread-pool | 9 | 291 | 固定线程数、任务异常、构造失败清理、排空退出 |
| 09-parallel-algorithms | 10 | 319 | 执行策略契约、普通 reduce、可选 seq 探针 |
| 10-testing-debugging | 11 | 330 | 确定性丢失更新、原子操作粒度、工具限制 |

覆盖原书的主要主题，不等于逐节实现全书。进一步实验见下表。不能将教学类当成已经完成生产验证的通用库。

## 跨章节实验

| 练习 | 学习目标 | 边界 |
| --- | --- | --- |
| [16 内存序](../book/src/concurrency/16-memory-orders.md) | 六种顺序及双向发布 | 用静态断言约束本题的顺序选择 |
| [17 栈](../book/src/concurrency/17-lock-free-stack.md)与[18 队列](../book/src/concurrency/18-lock-free-queue.md) | 比较交换和线性化点 | 批次结束后释放，分配器和原子实现影响进展保证 |
| [19 ABA](../book/src/concurrency/19-aba-reclamation.md)与[20 危险指针](../book/src/concurrency/20-hazard-pointers.md) | 识别过期观察，推迟删除 | 单保护槽，写者串行扫描 |
| [21 工作窃取](../book/src/concurrency/21-work-stealing.md) | 本地取尾和窃取队首 | 两个带锁双端队列，独立于[通用线程池](../book/src/projects/03-thread-pool.md) |
| [22 排序](../book/src/concurrency/22-parallel-sort.md)与[23 查找](../book/src/concurrency/23-parallel-find.md) | 任务预算、合并和最早匹配 | 验证结果，避免以耗时断言加速 |
| [24 检测实验](../book/src/concurrency/24-thread-sanitizer.md) | TSan 与业务不变量 | 只覆盖实际执行的访问路径 |

[消息框架](../book/src/projects/06-messaging.md)和 [ATM](../book/src/projects/07-atm.md) 把附录 C 的请求与回复模型拆成两个教学项目，覆盖拒绝、取消、关闭和排空。练习中的模拟口令与余额仅用于验证状态转换。

## 工程约定

- 中文练习：`src/concurrency/tests/<topic>/0.cpp`。
- 英文镜像：`src/en/concurrency/tests/<topic>/0.cpp`，与中文使用同一练习 id。
- 参考答案：`solutions/tests/concurrency/<topic>/0.cpp`。
- 文档：两本电子书各自的 `concurrency/`，章节 id 与练习路径一致。
- 全部练习按项目 C++23 模块环境编译；文档使用标准头文件，并标出示例最低版本。

Provider 将 concurrency 放在 C++ 基础章节之后，支持 `d2x checker concurrency-00-overview-0`。英文练习由 `.d2x.json` 的 `lang=en` 选择；也可直接通过 mcpp 的工程路径运行，无需切换配置。

## 验证入口

```bash
python3 scripts/ci/check-project.py
python3 -m unittest discover -s scripts/ci -p 'test_doc_examples.py'
python3 -m unittest discover -s scripts/ci -p 'test_concurrency.py'
python3 scripts/ci/doc-examples.py --report /tmp/d2mcpp-doc-examples.json
mcpp test -p solutions concurrency/
mcpp test -p solutions
mcpp run -q -p d2x/buildtools -- exercises
bash book/build.sh
```

全新练习含未定义的填空标识符，必须编译失败；答案替换对应填空并移除 wait 后应通过。CI 的 exercise/checker E2E 已纳入新工程。覆盖还原脚本有脏树保护，不在有未提交练习修改的工作区强制执行。

每个并发章节至少一个运行检查，验证最低标准与 C++23；额外回归直接提取文章实现，覆盖多生产者/消费者、关闭唤醒两类等待者、线程池待处理任务排空、任务异常后继续工作，以及双语/答案一致性。并发运行有超时限制；不使用 sleep 时长或吞吐作为正确性断言，不运行数据竞争反例。

## 版本与验证边界

原书涉及的并发 TS 接口必须和正式标准区分，例如标准 C++23 future 没有 then。jthread/stop_token 是 C++20 额外说明；本次没有增加必须依赖这些类型的练习，以便维持文档的 C++11/17 基线。

执行策略依赖标准库实现及其后端。特性探针在 `__cpp_lib_parallel_algorithm` 可用时检查 seq 重载，否则检查普通 reduce；不能据此宣称 par 后端已经工作。GCC/Clang 文档 CI 会复用检查器；跨平台结果以实际 CI 为准。

常规编译和运行不能证明无数据竞争，也不能证明所有调度都正确。TSan/ASan 应在匹配的宿主工具链上分别运行，不能把普通回归结果写成 sanitizer 结果。
