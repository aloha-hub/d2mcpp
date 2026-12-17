# Advanced exercises

Finish `0.cpp` before trying `1.cpp` in the same directory. Follow the workbook numbers below. Read `run_case()`, predict the outcome, then fill the blanks. Change one input and explain which checks detect it. Append the full ID in the last column to `d2x checker`.

**Where to start**　Begin at 01 for language rules, 07 for templates, 15 for concurrency, or 23 for project failures. The table gives the example standard. The exercise workspace uses C++23.

```bash
d2x checker templates-09-perfect-forwarding-1
mcpp test -p solutions templates/09-perfect-forwarding/1
```

## Language and library

| No. | Lab and baseline | Checker ID |
| --- | --- | --- |
| 01 | [Writable member access through decltype](../cpp11/44-inspect-types.md) · C++11 | `cpp11-44-inspect-types-1` |
| 02 | [Equal lengths, different traversal costs](../cpp11/46-tag-dispatch.md) · C++11 | `cpp11-46-tag-dispatch-1` |
| 03 | [Preserving a live connection on replacement failure](../cpp14/08-make-unique.md) · C++14 | `cpp14-08-make-unique-1` |
| 04 | [Argument position and evaluation order](../cpp14/09-index-sequence.md) · C++14 | `cpp14-09-index-sequence-1` |
| 05 | [Parsing a port from a bounded view](../cpp17/13-string-view.md) · C++17 | `cpp17-13-string-view-1` |
| 06 | [Move a payload while preserving receiver identity](../cpp17/15-apply-invoke.md) · C++17 | `cpp17-15-apply-invoke-1` |

## Template deduction and instantiation

| No. | Lab and baseline | Checker ID |
| --- | --- | --- |
| 07 | [Let the sample row choose the type](../templates/01-template-deduction.md) · C++11 | `templates-01-template-deduction-1` |
| 08 | [Resolve overlapping partial specializations](../templates/02-specialization.md) · C++11 | `templates-02-specialization-1` |
| 09 | [Read queue depth in priority order](../templates/06-sfinae.md) · C++11 | `templates-06-sfinae-1` |
| 10 | [Forward the receiver and preserve the accessor result](../templates/09-perfect-forwarding.md) · C++14 | `templates-09-perfect-forwarding-1` |
| 11 | [Find the first matching column](../templates/11-typelist.md) · C++11 | `templates-11-typelist-1` |
| 12 | [Wait for a complete derived type](../templates/12-crtp.md) · C++14 | `templates-12-crtp-1` |
| 13 | [Protect unread elements during in-place reversal](../templates/14-expression-templates.md) · C++14 | `templates-14-expression-templates-1` |
| 14 | [Report the first oversized field](../templates/17-template-project.md) · C++17 | `templates-17-template-project-1` |

## Concurrency and reclamation

| No. | Lab and baseline | Checker ID |
| --- | --- | --- |
| 15 | [Retry an entire batch without losing ownership](../concurrency/05-lock-based-queue.md) · C++17 | `concurrency-05-lock-based-queue-1` |
| 16 | [Who settles a future when shutdown drops queued work?](../concurrency/08-thread-pool.md) · C++11 | `concurrency-08-thread-pool-1` |
| 17 | [Reserve worker slots and memory pages in one CAS](../concurrency/13-cas-budget.md) · C++11 | `concurrency-13-cas-budget-1` |
| 18 | [Stop between computing a chunk and committing it](../concurrency/15-cooperative-stop.md) · C++11 | `concurrency-15-cooperative-stop-1` |
| 19 | [Can both producers see the complete sum?](../concurrency/16-memory-orders.md) · C++11 | `concurrency-16-memory-orders-1` |
| 20 | [Break a two-bit generation tag in four updates](../concurrency/19-aba-reclamation.md) · C++11 | `concurrency-19-aba-reclamation-1` |
| 21 | [Two readers share a retirement list](../concurrency/20-hazard-pointers.md) · C++11 | `concurrency-20-hazard-pointers-1` |
| 22 | [Both queues are empty. Can the workers exit?](../concurrency/21-work-stealing.md) · C++11 | `concurrency-21-work-stealing-1` |

## Project failures and recovery

| No. | Lab and baseline | Checker ID |
| --- | --- | --- |
| 23 | [Can a bookmark outlive its document?](../projects/00-smart-pointer.md) · C++17 | `projects-00-smart-pointer-1` |
| 24 | [What if the second callback fails to copy?](../projects/01-function.md) · C++17 | `projects-01-function-1` |
| 25 | [When is lookup by type unambiguous?](../projects/02-tuple.md) · C++17 | `projects-02-tuple-1` |
| 26 | [Who wakes the future when work is cancelled?](../projects/03-thread-pool.md) · C++17 | `projects-03-thread-pool-1` |
| 27 | [Preserve recency when replacement fails](../projects/04-lru-cache.md) · C++17 | `projects-04-lru-cache-1` |
| 28 | [Implement flush with a queue marker](../projects/05-async-logger.md) · C++17 | `projects-05-async-logger-1` |
| 29 | [Drain or cancel while preserving unsent messages](../projects/06-messaging.md) · C++17 | `projects-06-messaging-1` |
| 30 | [How do you retry after losing a reply?](../projects/07-atm.md) · C++17 | `projects-07-atm-1` |
