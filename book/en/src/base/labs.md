# Labs and project guide

[30 advanced exercises and checker commands](./advanced.md)

Use the standard chapters to study individual language rules. Follow a lab sequence to combine them. Each link opens a separate exercise with a reference implementation. Existing exercise IDs remain valid.

## Template programming · 18 lessons

| Stage | Exercises | Check |
| --- | --- | --- |
| 00-04 Types and packs | [Deduction](../templates/01-template-deduction.md), [packs](../templates/04-variadic-templates.md) | What happens to an array bound or an empty pack? |
| 05-09 Constraints | [Traits](../templates/05-type-traits.md), [enable_if](../templates/07-enable-if.md), [forwarding](../templates/09-perfect-forwarding.md) | Remove an unsuitable constructor from consideration. |
| 10-13 Structure | [Typelist](../templates/11-typelist.md), [CRTP](../templates/12-crtp.md), [policy classes](../templates/13-policy-based-design.md) | Separate compile-time choices from object ownership. |
| 14-17 Composition | [Expressions](../templates/14-expression-templates.md), [detection](../templates/15-detection-idiom.md), [report writer](../templates/17-template-project.md) | Which errors need runtime checks? |

```bash
d2x checker templates-00-template-basics-0
mcpp test -p solutions templates/
```

## Advanced concurrency

Draw a path from a writer to a reader. Mark synchronization, last use and the earliest safe time to reclaim each object.

- **16-20**  Follow [orders](../concurrency/16-memory-orders.md), [stack](../concurrency/17-lock-free-stack.md), [queue](../concurrency/18-lock-free-queue.md), [ABA](../concurrency/19-aba-reclamation.md) and [hazard pointers](../concurrency/20-hazard-pointers.md). Compare batch reclamation with a snapshot protected by a single reader.
- **21-24**  Explore [stealing](../concurrency/21-work-stealing.md), [sorting](../concurrency/22-parallel-sort.md), [search](../concurrency/23-parallel-find.md) and [ThreadSanitizer](../concurrency/24-thread-sanitizer.md). Check exact delivery and agreement with a sequential result before running the sanitizer.

## Eight projects

| Project | Change one condition |
| --- | --- |
| [00 Smart pointer](../projects/00-smart-pointer.md) | Copy, move, release the last owner and check destruction. |
| [01 Function](../projects/01-function.md) | Call an empty wrapper and compare state in mutable copies. |
| [02 Tuple](../projects/02-tuple.md) | Mutate one of two elements with identical types. |
| [03 Thread pool](../projects/03-thread-pool.md) | Submit a move-only argument and a throwing task, then drain. |
| [04 Concurrent LRU](../projects/04-lru-cache.md) | Compare eviction after peek and get. |
| [05 Async logger](../projects/05-async-logger.md) | Check sink failure at shutdown. |
| [06 Typed channel](../projects/06-messaging.md) | Send a move-only value, close and drain. |
| [07 ATM](../projects/07-atm.md) | Cancel before withdrawing and verify the session ends. |

```bash
d2x checker projects-03-thread-pool-0
mcpp test -p solutions projects/
```

Edit `src/en/projects/tests/03-thread-pool/0.cpp` and remove `d2x::wait()` after reviewing the checks. Compare with `solutions/tests/projects/03-thread-pool/0.cpp`. Exercises use C++23. Each example specifies its own baseline.

[Reading map](./reading-map.md) · [Standard versions](./language-rules.md) · [Setup](./chapter_1.md)
