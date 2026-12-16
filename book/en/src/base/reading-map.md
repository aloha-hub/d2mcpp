# Template path and reading map

[Lab guide](./labs.md) · [18 template labs](../templates/00-template-basics.md) · [Projects](../projects/00-smart-pointer.md)

The links use the course directory numbers. 14·09 means `src/en/cpp14/tests/09-index-sequence/`. Exercises use C++23. Read examples at their indicated minimum standard.

Legacy paths keep progress stable. [Explicit bool](../cpp17/11-explicit-bool.md) dates to C++11 and [digit separators](../cpp17/10-numeric-literals.md) to C++14. Compare C++14 and C++17 in the [prvalue experiment](../cpp11/05-move-semantics.md).

## Five template questions

| Question | Path | Experiment |
| --- | --- | --- |
| What is deduced? | [11·19](../cpp11/19-template-basics.md) → [11·24](../cpp11/24-template-type-deduction.md) → [11·44](../cpp11/44-inspect-types.md) | Check array bounds by value and by reference. |
| When is a name known? | [11·14](../cpp11/14-type-alias.md) → [11·45](../cpp11/45-dependent-names.md) → [11·21](../cpp11/21-sfinae.md) | Remove typename and identify the parsing error. |
| Which implementation is viable? | [11·25](../cpp11/25-universal-reference-overload.md) → [11·46](../cpp11/46-tag-dispatch.md) → [17·14](../cpp17/14-detection.md) → [17·01](../cpp17/01-if-constexpr.md) | Add a const size overload. |
| How do you unpack arguments? | [11·15](../cpp11/15-variadic-templates.md) → [14·09](../cpp14/09-index-sequence.md) → [17·05](../cpp17/05-fold-expressions.md) → [17·15](../cpp17/15-apply-invoke.md) | Reorder fields, then check receiver identity. |
| Who owns the argument? | [11·20](../cpp11/20-perfect-forwarding.md) → [14·03](../cpp14/03-lambda-init-capture.md) → [14·07](../cpp14/07-decltype-auto-forward.md) → [MT·08](../concurrency/08-thread-pool.md) | Move an exclusive resource into a task. |

**Capstone**  Send [17·16](../cpp17/16-variant.md) commands through [MT·14](../concurrency/14-mailbox.md) and attach a reply channel to every debit. Decide whether to share the result using [MT·12](../concurrency/12-shared-future.md). Move a noncopyable promise on both queue paths. Deposit eight, reject a debit of ten and accept three. Expect five, reject new requests after shutdown and resolve all accepted requests. Use [MT·10](../concurrency/10-testing-debugging.md) to control scheduling without sleeps.

## Using page numbers

These are one-based start pages of the supplied Chinese PDFs. Links indicate related experiments, including extra C++17 material. Lessons 00-10 use second edition numbering. For Chapter 10 of the Chen translation go directly to MT·10.

## Scott Meyers · Effective Modern C++

Chinese compilation, 202 pages.

| Item | Page | Reading focus | Lesson |
| --- | --- | --- | --- |
| 1 | 4 | Template deduction | [11·24](../cpp11/24-template-type-deduction.md) |
| 2 | 10 | auto and braced lists | [11·00](../cpp11/00-auto-and-decltype.md) |
| 3 | 14 | decltype and references | [14·01](../cpp14/01-decltype-auto.md) |
| 4 | 19 | Inspecting types | [11·44](../cpp11/44-inspect-types.md) |
| 5 | 23 | Avoiding conversion with auto | [11·00](../cpp11/00-auto-and-decltype.md) |
| 6 | 27 | Proxy lifetime | [11·42](../cpp11/42-auto-proxy-types.md) |
| 7 | 31 | List constructors | [11·28](../cpp11/28-list-init-pitfalls.md) |
| 8 | 38 | Null pointers | [11·12](../cpp11/12-nullptr.md) |
| 9 | 41 | Alias templates | [11·14](../cpp11/14-type-alias.md) |
| 10 | 45 | Scoped enums | [11·06](../cpp11/06-scoped-enums.md) |
| 11 | 51 | Deleted functions | [11·01](../cpp11/01-default-and-delete.md) |
| 12 | 55 | Overriding | [11·02](../cpp11/02-final-and-override.md) |
| 13 | 60 | Const iterators | [11·29](../cpp11/29-const-iterator.md) |
| 14 | 63 | Exception guarantees | [11·23](../cpp11/23-range-for-and-noexcept.md) |
| 15 | 67 | Relaxed constexpr | [14·06](../cpp14/06-relaxed-constexpr.md) |
| 16 | 71 | Thread-safe const | [11·43](../cpp11/43-const-thread-safe.md) |
| 17 | 75 | Special members | [11·26](../cpp11/26-special-member-generation.md) |
| 18 | 79 | Unique ownership | [11·27](../cpp11/27-smart-pointers.md) |
| 19 | 84 | Shared ownership | [11·27](../cpp11/27-smart-pointers.md) |
| 20 | 90 | Weak observers | [11·27](../cpp11/27-smart-pointers.md) |
| 21 | 93 | Factory arguments | [14·08](../cpp14/08-make-unique.md) |
| 22 | 99 | Pimpl and incomplete types | [11·27](../cpp11/27-smart-pointers.md) |
| 23 | 106 | Move and forward | [11·20](../cpp11/20-perfect-forwarding.md) |
| 24 | 112 | Forwarding references | [11·24](../cpp11/24-template-type-deduction.md) |
| 25 | 117 | Forwarding at the final use | [11·20](../cpp11/20-perfect-forwarding.md) |
| 26 | 122 | Overload competition | [11·25](../cpp11/25-universal-reference-overload.md) |
| 27 | 126 | Tag dispatch | [11·46](../cpp11/46-tag-dispatch.md) |
| 28 | 134 | Reference collapsing | [11·44](../cpp11/44-inspect-types.md) |
| 29 | 138 | Move cost | [11·30](../cpp11/30-move-assumptions.md) |
| 30 | 140 | Forwarding failures | [11·31](../cpp11/31-forwarding-failures.md) |
| 31 | 146 | Capture lifetime | [11·32](../cpp11/32-default-capture.md) |
| 32 | 153 | Init capture | [14·03](../cpp14/03-lambda-init-capture.md) |
| 33 | 157 | Forwarding with decltype | [14·07](../cpp14/07-decltype-auto-forward.md) |
| 34 | 160 | Lambdas and bind | [11·33](../cpp11/33-lambda-vs-bind.md) |
| 35 | 166 | Task results | [11·36](../cpp11/36-task-based.md) |
| 36 | 169 | Launch policy | [11·37](../cpp11/37-launch-policy.md) |
| 37 | 172 | Thread lifetime | [11·38](../cpp11/38-thread-raii.md) |
| 38 | 177 | Future destruction | [11·39](../cpp11/39-future-dtor.md) |
| 39 | 180 | One-shot broadcast | [MT·12](../concurrency/12-shared-future.md) |
| 40 | 185 | Atomics and volatile | [11·41](../cpp11/41-atomic-vs-volatile.md) |
| 41 | 190 | Pass by value | [11·34](../cpp11/34-pass-by-value.md) |
| 42 | 197 | Emplacement | [11·35](../cpp11/35-emplace.md) |

## Anthony Williams · C++ Concurrency in Action

Chen translation, 527 pages. B and D link to related exercises. Chapter 7 labs compare batch reclamation and single-reader hazard protection. Chapter 9 adds two-queue work stealing and a generic thread pool. Appendix C leads to a single-account ATM project.

| Chapter | Page | Reading focus | Lesson |
| --- | --- | --- | --- |
| 1 | 10 | Sequential baseline | [MT·00](../concurrency/00-overview.md) |
| 2 | 22 | Thread lifetime | [MT·01](../concurrency/01-thread-management.md) |
| 3 | 40 | Locks and initialization | [MT·02](../concurrency/02-shared-data.md) · [MT·11](../concurrency/11-call-once.md) · [14·10](../cpp14/10-shared-lock.md) |
| 4 | 71 | Synchronization and messages | [MT·03](../concurrency/03-synchronization.md) · [MT·12](../concurrency/12-shared-future.md) · [MT·14](../concurrency/14-mailbox.md) |
| 5 | 109 | Publication and CAS | [MT·04](../concurrency/04-memory-model.md) · [MT·13](../concurrency/13-cas-budget.md) · [Orders](../concurrency/16-memory-orders.md) |
| 6 | 153 | Bounded queues | [MT·05](../concurrency/05-lock-based-queue.md) · [LRU](../projects/04-lru-cache.md) |
| 7 | 186 | Slot reuse and CAS | [MT·06](../concurrency/06-lock-free-spsc.md) · [MT·13](../concurrency/13-cas-budget.md) · [Stack](../concurrency/17-lock-free-stack.md) · [Queue](../concurrency/18-lock-free-queue.md) · [ABA](../concurrency/19-aba-reclamation.md) · [HP](../concurrency/20-hazard-pointers.md) |
| 8 | 231 | Partitioning | [MT·07](../concurrency/07-concurrent-design.md) · [Sort](../concurrency/22-parallel-sort.md) · [Find](../concurrency/23-parallel-find.md) |
| 9 | 277 | Drain versus stop | [MT·08](../concurrency/08-thread-pool.md) · [MT·15](../concurrency/15-cooperative-stop.md) · [Steal](../concurrency/21-work-stealing.md) · [Pool](../projects/03-thread-pool.md) |
| 10 | 304 | Deterministic races | [MT·10](../concurrency/10-testing-debugging.md) · [TSan](../concurrency/24-thread-sanitizer.md) |
| A | 317 | Language recap | [11·05](../cpp11/05-move-semantics.md) · [11·15](../cpp11/15-variadic-templates.md) · [11·20](../cpp11/20-perfect-forwarding.md) |
| B | 344 | Comparing contracts | [MT·01](../concurrency/01-thread-management.md) · [MT·03](../concurrency/03-synchronization.md) |
| C | 346 | Mailbox protocol | [MT·14](../concurrency/14-mailbox.md) · [17·16](../cpp17/16-variant.md) · [Channel](../projects/06-messaging.md) · [ATM](../projects/07-atm.md) |
| D | 365 | Library reference | [MT·03](../concurrency/03-synchronization.md) · [MT·04](../concurrency/04-memory-model.md) |
