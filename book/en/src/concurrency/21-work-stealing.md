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

## IV. Practice

- 0 - [Take from the back locally and from the front when stealing. Remove the task from the same end.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/21-work-stealing/0.cpp)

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
