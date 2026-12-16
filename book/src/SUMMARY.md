# Summary

- [README](./README.md)

# 阅读准备

- [序言](./base/chapter_0.md)
- [使用说明](./base/chapter_1.md)
- [规则与版本速查](./base/language-rules.md)

# C++11核心语言特性

- [auto和decltype - 类型自动推导](./cpp11/00-auto-and-decltype.md)
- [default 和 delete - 显式控制特殊成员函数](./cpp11/01-default-and-delete.md)
- [final 和 override - 虚函数重写控制](./cpp11/02-final-and-override.md)
- [尾置返回类型 - trailing return type](./cpp11/03-trailing-return-type.md)
- [右值引用 - rvalue reference](./cpp11/04-rvalue-references.md)
- [移动语义 - move semantics](./cpp11/05-move-semantics.md)
- [强类型枚举 - scoped enums](./cpp11/06-scoped-enums.md)
- [常量表达式 - constexpr](./cpp11/07-constexpr.md)
- [字面值类型 - literal type](./cpp11/08-literal-type.md)
- [列表初始化](./cpp11/09-list-initialization.md)
- [委托构造函数](./cpp11/10-delegating-constructors.md)
- [继承构造函数](./cpp11/11-inherited-constructors.md)
- [nullptr - 指针字面量](./cpp11/12-nullptr.md)
- [long long - 64位整数类型](./cpp11/13-long-long.md)
- [using - 类型别名和别名模板](./cpp11/14-type-alias.md)
- [可变参数模板 - variadic templates](./cpp11/15-variadic-templates.md)
- [广义联合体](./cpp11/16-generalized-unions.md)
- [POD 类型](./cpp11/17-pod-type.md)
- [lambda 表达式](./cpp11/18-lambda.md)
- [模板基础与特化](./cpp11/19-template-basics.md)
- [完美转发 - perfect forwarding](./cpp11/20-perfect-forwarding.md)
- [SFINAE - 替换失败不是错误](./cpp11/21-sfinae.md)
- [static_assert - 编译期断言](./cpp11/22-static-assert.md)
- [范围 for 与 noexcept](./cpp11/23-range-for-and-noexcept.md)
- [模板类型推导](./cpp11/24-template-type-deduction.md)
- [通用引用的重载陷阱](./cpp11/25-universal-reference-overload.md)
- [特殊成员函数的生成规则](./cpp11/26-special-member-generation.md)
- [智能指针](./cpp11/27-smart-pointers.md)
- [列表初始化的陷阱](./cpp11/28-list-init-pitfalls.md)
- [优先使用 const_iterator](./cpp11/29-const-iterator.md)
- [对移动操作的清醒认识](./cpp11/30-move-assumptions.md)
- [完美转发失败的情形](./cpp11/31-forwarding-failures.md)
- [避免使用默认捕获模式](./cpp11/32-default-capture.md)
- [优先 lambda 而非 std::bind](./cpp11/33-lambda-vs-bind.md)
- [按值传递可拷贝且移动廉价的参数](./cpp11/34-pass-by-value.md)
- [优先使用 emplace 而非 insert](./cpp11/35-emplace.md)
- [优先基于任务而非基于线程](./cpp11/36-task-based.md)
- [异步为必须时指定 launch::async](./cpp11/37-launch-policy.md)
- [让 std::thread 在所有路径上可汇合](./cpp11/38-thread-raii.md)
- [关注 future 的析构行为](./cpp11/39-future-dtor.md)
- [用 void future 做一次性事件通信](./cpp11/40-promise-future.md)
- [并发用 atomic, 特殊内存才用 volatile](./cpp11/41-atomic-vs-volatile.md)
- [代理类与显式类型初始化](./cpp11/42-auto-proxy-types.md)
- [让 const 成员函数线程安全](./cpp11/43-const-thread-safe.md)

# C++14核心语言特性

- [泛型 lambda - generic lambdas](./cpp14/00-generic-lambdas.md)
- [decltype(auto) - 保留引用的类型推导](./cpp14/01-decltype-auto.md)
- [返回类型推导 - return type deduction](./cpp14/02-return-type-deduction.md)
- [lambda 初始化捕获 - lambda init capture](./cpp14/03-lambda-init-capture.md)
- [变量模板 - variable templates](./cpp14/04-variable-templates.md)
- [泛型 lambda 与参数包](./cpp14/05-generic-lambda-pack.md)
- [放宽的 constexpr - relaxed constexpr](./cpp14/06-relaxed-constexpr.md)
- [对 auto&& 形参使用 decltype](./cpp14/07-decltype-auto-forward.md)

# C++17核心语言特性

- [结构化绑定 - structured bindings](./cpp17/00-structured-bindings.md)
- [if constexpr - 编译期分支](./cpp17/01-if-constexpr.md)
- [内联变量 - inline variables](./cpp17/02-inline-variables.md)
- [嵌套命名空间 - nested namespaces](./cpp17/03-nested-namespaces.md)
- [类模板实参推导 - CTAD](./cpp17/04-ctad.md)
- [折叠表达式 - fold expressions](./cpp17/05-fold-expressions.md)
- [auto 非类型模板参数 - auto NTTP](./cpp17/06-auto-nttp.md)
- [聚合与默认成员初始化 - NSDMI aggregate](./cpp17/07-nsdmi-aggregate.md)
- [标准属性 - attributes](./cpp17/08-attributes.md)
- [constexpr lambda](./cpp17/09-constexpr-lambda.md)
- [数字字面量 - binary literals and digit separators](./cpp17/10-numeric-literals.md)
- [显式布尔转换 - explicit operator bool](./cpp17/11-explicit-bool.md)

# 并发编程实战

- [学习路线与第一个并发程序](./concurrency/00-overview.md)
- [线程管理与生命周期](./concurrency/01-thread-management.md)
- [共享数据、锁与不变量](./concurrency/02-shared-data.md)
- [条件变量、future 与等待期限](./concurrency/03-synchronization.md)
- [内存模型与原子操作](./concurrency/04-memory-model.md)
- [有界队列、背压与关闭协议](./concurrency/05-lock-based-queue.md)
- [无锁入门：SPSC 环形队列](./concurrency/06-lock-free-spsc.md)
- [任务划分、局部归约与性能](./concurrency/07-concurrent-design.md)
- [线程池、异常传递与排空退出](./concurrency/08-thread-pool.md)
- [执行策略与并行归约](./concurrency/09-parallel-algorithms.md)
- [并发测试、逻辑竞争与调试](./concurrency/10-testing-debugging.md)

# 其他

- [更新日志](changelog.md)
- [常见问题](fqa.md)
