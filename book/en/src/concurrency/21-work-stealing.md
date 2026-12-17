<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/21-work-stealing.html
[English]: ./21-work-stealing.html

# Work stealing with deques

Chapter 9 considers how to distribute scheduling work. Use C++11 threads, mutexes and two deques so an idle worker can take tasks from its peer.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/deque) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/21-work-stealing.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/21-work-stealing/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

If all work starts on queue 0, worker 1 will leave early if it checks only its own queue. Trying the opposite end of another deque lets idle workers help with an uneven load.

## I. Basic usage and scenarios

Owners take the newest task from the back of their own deque. An idle worker steals the oldest task from the front of its peer’s deque. Lock one queue at a time. Test, move and remove in one critical section. Invoke user code after `claim` returns and the lock is gone.

In the initial queue `[0, 1, …, 63]`, thieves use the left end and the owner uses the right. Worker IDs are 0 and 1, so `1 - owner` identifies the peer.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <array>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <utility>
#include <vector>

using Task = std::function<int()>;

class WorkQueues {
    struct Lane {
        std::mutex mutex;
        std::deque<Task> tasks;
    };
    std::array<Lane, 2> lanes_;

    Task take(std::size_t i, bool local) {
        auto& lane = lanes_.at(i);
        std::lock_guard<std::mutex> lock(lane.mutex);
        auto& q = lane.tasks;
        if (q.empty()) return {};
        Task job = std::move(local ? q.back() : q.front());
        if (local) q.pop_back();
        else q.pop_front();
        return job;
    }
public:
    void submit(std::size_t owner, Task task) {
        auto& lane = lanes_.at(owner);
        std::lock_guard<std::mutex> lock(lane.mutex);
        lane.tasks.push_back(std::move(task));
    }

    Task claim(std::size_t owner) {
        Task job = take(owner, true);
        if (!job) job = take(1 - owner, false);
        return job;
    }

    std::vector<int> drain(std::size_t owner) {
        std::vector<int> output;
        while (Task job = claim(owner)) output.push_back(job());
        return output;
    }
};

bool run_case() {
    WorkQueues queues;
    for (int id = 0; id < 64; ++id)
        queues.submit(0, [id] { return id; });
    auto local = queues.claim(0);
    if (!local || local() != 63) return false;
    auto thief = std::async(std::launch::async, [&] {
        Task job = queues.claim(1);
        return job ? job() : -1;
    });
    if (thief.get() != 0) return false;

    for (int id = 64; id < 70; ++id)
        queues.submit(1, [id] { return id; });
    auto worker = std::async(std::launch::async, [&] { return queues.drain(1); });
    auto outputs = queues.drain(0);
    auto other = worker.get();
    outputs.insert(outputs.end(), other.begin(), other.end());
    outputs.push_back(0);
    outputs.push_back(63);
    std::sort(outputs.begin(), outputs.end());
    if (outputs.size() != 70) return false;
    for (int i = 0; i < 70; ++i) if (outputs[i] != i) return false;
    return !queues.claim(0) && !queues.claim(1);
}

int main() { return !run_case(); }
```

**Trace the result**

The owner of queue 0 first gets 63. Queue 1 is empty so a second thread must steal 0. Add six tasks to queue 1 and let two workers drain concurrently. Combine their local outputs and the first two results to verify that every ID from 0 to 69 appears once. No balancing ratio is assumed.

## II. Real-world case - MSVC STL `<execution>`

[execution · L735-L743](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/execution#L735-L743) (abridged, with internal macros and names from the repository snapshot).

```cpp
            --_Idx;
            if (_Idx == _Id) {
                return _Steal_result::_Abort;
            }

            if (_Team->_Queues[_Idx]._Steal(_Val)) {
                return _Steal_result::_Success;
            }
        }
```

The library’s parallel algorithms also visit other queues and try to steal. `_Abort` means this attempt obtained no work. The caller separately decides whether the whole team has finished. Our deques use ordinary mutexes for the same scheduling idea.

## III. Caveats

Submit only nonempty tasks that return normally. No new work arrives during draining, so queues can only shrink. Wait for both workers to finish before assuming all tasks have run. If tasks can submit children, track queued and running work and define wakeup and shutdown protocols. Lock contention and task migration also have a cost.

## Advanced lab · Both queues are empty. Can the workers exit?

In a tree traversal, processing a parent discovers its children. Only the root arrives from outside. Define `pending` as **queued plus running**. Claiming moves one job between these categories without changing their sum. Completing a parent with k children changes the total by k − 1.

| Event | Queued | Running | Pending | Idle worker's decision |
| --- | --- | --- | --- | --- |
| A claims root 1 | Empty | A holds 1 | 1 | B returns `idle` |
| A finishes 1 with 2 and 3 | 2, 3 | None | 2 | Stealing is possible |
| B steals 2, A takes and finishes 3 locally | Empty | B holds 2 | 1 | A returns `idle` |
| B finishes 2 with 4 | 4 | None | 1 | A can steal 4 |
| A finishes 4 | Empty | None | 0 | Both return `done` |

Test one claim or completion at a time without a polling loop. Each of the two workers can hold one claim. Use unique positive task IDs and reserve zero for an empty running slot. One mutex covers both queues and the count so we can focus on the termination rule.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <future>
#include <list>
#include <mutex>

class TaskTree {
    std::mutex mutex_;
    std::list<int> queues_[2];
    int running_[2] = {};
    std::size_t pending_ = 1;
public:
    enum { busy = -2, done = -1, idle = 0 };
    TaskTree() { queues_[0].push_back(1); }

    int claim(bool worker) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (running_[worker]) return busy;
        auto& local = queues_[worker];
        auto& peer = queues_[!worker];
        if (local.empty() && peer.empty())
            return pending_ == 0 ? done : idle;
        if (!local.empty()) {
            running_[worker] = local.back();
            local.pop_back();
        } else {
            running_[worker] = peer.front();
            peer.pop_front();
        }
        return running_[worker];
    }

    bool finish(bool worker, int id, std::list<int> children) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (id <= 0 || running_[worker] != id) return false;
        for (int child : children) if (child <= 0) return false;
        pending_ = pending_ - 1 + children.size();
        auto& q = queues_[worker];
        q.splice(q.end(), children);
        running_[worker] = 0;
        return true;
    }
};

bool run_case() {
    TaskTree tree;
    const bool a = false, b = true;
    if (tree.claim(a) != 1 || tree.claim(a) != TaskTree::busy ||
        tree.claim(b) != TaskTree::idle || tree.finish(b, 1, {}) ||
        tree.finish(a, 1, {2, 0}) || !tree.finish(a, 1, {2, 3}) ||
        tree.finish(a, 1, {})) return false;

    auto thief = std::async(std::launch::async, [&] { return tree.claim(b); });
    int local = tree.claim(a);
    if (thief.get() != 2 || local != 3 || tree.finish(b, 3, {}) ||
        !tree.finish(a, 3, {}) || tree.claim(a) != TaskTree::idle)
        return false;
    if (!tree.finish(b, 2, {4}) || tree.claim(a) != 4 ||
        tree.claim(b) != TaskTree::idle || !tree.finish(a, 4, {}))
        return false;
    return tree.claim(a) == TaskTree::done && tree.claim(b) == TaskTree::done;
}

int main() { return !run_case(); }
```

**Diagnose early exit.** If claiming the root immediately leads to `done`, check whether claiming reduced the count. If `idle` persists at the end, check that publishing children also discharged the parent. The thief and owner claim opposite ends, so they must get 2 and 3 respectively in either lock order.

Build the child list before entry. Under the lock validate ownership and IDs, then commit the count change, splice and cleared running slot together. The total must fit and every claimant must eventually report completion. A scheduler also needs exception handling, wakeups for idle workers and a final broadcast. If external submissions are possible, zero proves termination only after admission closes.

## IV. Practice

- 0 - [Take from the back locally and from the front when stealing. Remove the task from the same end.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/21-work-stealing/0.cpp)
- 1 - [Separate temporary idleness from completion, validate the owner and count children at commit.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/21-work-stealing/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/21-work-stealing/0.cpp`

```bash
d2x checker concurrency-21-work-stealing-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++11 suffices to demonstrate the scheduling policy. Compare the [thread pool](./08-thread-pool.md) lifecycle and the concurrency budget in [parallel sorting](./22-parallel-sort.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
