# Summary

- [README](./README.md)

# Getting Started

- [Preface](./base/chapter_0.md)
- [Usage Guide](./base/chapter_1.md)
- [Rules and standard versions](./base/language-rules.md)

# C++11 Core Language Features

- [Type Deduction - auto and decltype](./cpp11/00-auto-and-decltype.md)
- [Defaulted and Deleted Functions](./cpp11/01-default-and-delete.md)
- [final and override - Explicit Control of Virtual Function Behavior](./cpp11/02-final-and-override.md)
- [Trailing Return Type](./cpp11/03-trailing-return-type.md)
- [Rvalue References](./cpp11/04-rvalue-references.md)
- [Move Semantics](./cpp11/05-move-semantics.md)
- [Scoped Enums](./cpp11/06-scoped-enums.md)
- [constexpr - Compile-Time Computation](./cpp11/07-constexpr.md)
- [Literal Types](./cpp11/08-literal-type.md)
- [List Initialization](./cpp11/09-list-initialization.md)
- [Delegating Constructors](./cpp11/10-delegating-constructors.md)
- [Inherited Constructors](./cpp11/11-inherited-constructors.md)
- [nullptr - Pointer Literal](./cpp11/12-nullptr.md)
- [long long - 64-bit Integer Type](./cpp11/13-long-long.md)
- [using - Type Alias and Alias Template](./cpp11/14-type-alias.md)
- [Variadic Templates](./cpp11/15-variadic-templates.md)
- [Generalized Unions](./cpp11/16-generalized-unions.md)
- [POD Type](./cpp11/17-pod-type.md)
- [Lambda Expressions (translation pending)](./cpp11/18-lambda.md)
- [Templates and Specialization (translation pending)](./cpp11/19-template-basics.md)
- [Perfect Forwarding (translation pending)](./cpp11/20-perfect-forwarding.md)
- [SFINAE (translation pending)](./cpp11/21-sfinae.md)
- [static_assert (translation pending)](./cpp11/22-static-assert.md)
- [Range-for and noexcept (translation pending)](./cpp11/23-range-for-and-noexcept.md)
- [Template Type Deduction (translation pending)](./cpp11/24-template-type-deduction.md)
- [Universal Reference Overload Pitfalls (translation pending)](./cpp11/25-universal-reference-overload.md)
- [Special Member Generation (translation pending)](./cpp11/26-special-member-generation.md)
- [Smart Pointers (translation pending)](./cpp11/27-smart-pointers.md)
- [List Init Pitfalls (translation pending)](./cpp11/28-list-init-pitfalls.md)
- [Prefer const_iterator (translation pending)](./cpp11/29-const-iterator.md)
- [Move Assumptions (translation pending)](./cpp11/30-move-assumptions.md)
- [Forwarding Failures (translation pending)](./cpp11/31-forwarding-failures.md)
- [Avoid Default Capture (translation pending)](./cpp11/32-default-capture.md)
- [Lambda over std::bind (translation pending)](./cpp11/33-lambda-vs-bind.md)
- [Pass by Value (translation pending)](./cpp11/34-pass-by-value.md)
- [Prefer Emplacement (translation pending)](./cpp11/35-emplace.md)
- [Prefer Task-based Programming (translation pending)](./cpp11/36-task-based.md)
- [Specify launch::async When Needed (translation pending)](./cpp11/37-launch-policy.md)
- [Make std::thread Unjoinable on All Paths (translation pending)](./cpp11/38-thread-raii.md)
- [Future Destructor Behavior (translation pending)](./cpp11/39-future-dtor.md)
- [void Futures for One-shot Events (translation pending)](./cpp11/40-promise-future.md)
- [atomic for Concurrency, volatile for Special Memory (translation pending)](./cpp11/41-atomic-vs-volatile.md)
- [Proxy Types and auto (translation pending)](./cpp11/42-auto-proxy-types.md)
- [Thread-safe const Member Functions (translation pending)](./cpp11/43-const-thread-safe.md)

# C++14 Core Language Features

- [Generic Lambdas](./cpp14/00-generic-lambdas.md)
- [decltype(auto) (translation pending)](./cpp14/01-decltype-auto.md)
- [Return Type Deduction (translation pending)](./cpp14/02-return-type-deduction.md)
- [Lambda Init Capture (translation pending)](./cpp14/03-lambda-init-capture.md)
- [Variable Templates (translation pending)](./cpp14/04-variable-templates.md)
- [Generic Lambda with Parameter Pack (translation pending)](./cpp14/05-generic-lambda-pack.md)
- [Relaxed constexpr (translation pending)](./cpp14/06-relaxed-constexpr.md)
- [decltype with auto&& (translation pending)](./cpp14/07-decltype-auto-forward.md)

# C++17 Core Language Features

- [Structured Bindings (translation pending)](./cpp17/00-structured-bindings.md)
- [if constexpr (translation pending)](./cpp17/01-if-constexpr.md)
- [Inline Variables (translation pending)](./cpp17/02-inline-variables.md)
- [Nested Namespaces (translation pending)](./cpp17/03-nested-namespaces.md)
- [Class Template Argument Deduction (CTAD) (translation pending)](./cpp17/04-ctad.md)
- [Fold Expressions (translation pending)](./cpp17/05-fold-expressions.md)
- [auto Non-Type Template Parameter (translation pending)](./cpp17/06-auto-nttp.md)
- [Aggregates with NSDMI (translation pending)](./cpp17/07-nsdmi-aggregate.md)
- [Attributes (translation pending)](./cpp17/08-attributes.md)
- [constexpr Lambda (translation pending)](./cpp17/09-constexpr-lambda.md)
- [Numeric Literals (translation pending)](./cpp17/10-numeric-literals.md)
- [explicit operator bool (translation pending)](./cpp17/11-explicit-bool.md)

# Concurrency in practice

- [Roadmap and a first concurrent program](./concurrency/00-overview.md)
- [Thread ownership and lifetime](./concurrency/01-thread-management.md)
- [Shared data, locks, and invariants](./concurrency/02-shared-data.md)
- [Condition variables, futures, and deadlines](./concurrency/03-synchronization.md)
- [The memory model and atomics](./concurrency/04-memory-model.md)
- [A bounded queue with backpressure and close](./concurrency/05-lock-based-queue.md)
- [Nonblocking foundations: an SPSC ring](./concurrency/06-lock-free-spsc.md)
- [Partitioning, local reduction, and performance](./concurrency/07-concurrent-design.md)
- [A thread pool with futures and draining shutdown](./concurrency/08-thread-pool.md)
- [Execution policies and parallel reduction](./concurrency/09-parallel-algorithms.md)
- [Testing logical races and debugging](./concurrency/10-testing-debugging.md)

# Additional Resources

- [Changelog](changelog.md)
- [Frequently Asked Questions](fqa.md)
