<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../concurrency/15-cooperative-stop.html
[English]: ./15-cooperative-stop.html

# Cooperative stop and blocked waits

Chapter 9 discusses interruption. C++11 mutexes and a condition variable implement a one-way stop gate.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable/wait) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/15-cooperative-stop.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/15-cooperative-stop/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

A flag alone leaves sleepers blocked. A notification alone can arrive too early. Persist the decision and wake waiters.

## I. Basic usage and scenarios

Change state under the mutex and notify everyone after unlocking. Checking and entering the wait use the same mutex.

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <condition_variable>
#include <mutex>
#include <future>

template<class Signal>
void wake_waiters(Signal& signal) {
    signal.notify_all();
}

struct WakeProbe {
    bool all = false;
    void notify_all() { all = true; }
    void notify_one() { all = false; }
};

class StopGate {
    std::mutex m;
    std::condition_variable cv;
    bool stopped = false;
public:
    void request() {
        {
            std::lock_guard<std::mutex> lock(m);
            stopped = true;
        }
        wake_waiters(cv);
    }
    bool wait() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [&] { return stopped; });
        return stopped;
    }
};

bool run_case() {
    WakeProbe probe;
    wake_waiters(probe);
    if (!probe.all) return false;
    StopGate gate;
    auto worker = std::async(std::launch::async, [&] { return gate.wait(); });
    gate.request();
    gate.request();
    return worker.get() && gate.wait();
}

int main() { return !run_case(); }
```

**Check**　WakeProbe records the notification mode without depending on a schedule. A real condition variable then exercises repeated requests and late arrival.

**Trace the result**

The worker can arrive before or after cancellation. Repeated requests are harmless. A late synchronous wait returns immediately. get confirms completion.

## II. Real-world case - MSVC STL `<condition_variable>`

[condition_variable · L88-L90](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/condition_variable#L88-L90) (abridged, with internal macros and names from the repository snapshot).

```cpp
        while (!static_cast<bool>(_Pred())) {
            wait(_Lck);
        }
```

The predicate loop in condition_variable_any checks after every wake, including spurious ones.

## III. Caveats

A real queue waits for a stop or work. The next branch determines drain versus discard. Arbitrary blocking I/O needs its own timeout or cancellation protocol.

## Advanced lab · Stop between computing a chunk and committing it

An indexer builds summaries in chunks. When a page closes, its result list should be final by the time `request()` returns. A check only at the start of each iteration still permits late appends. Compute into a local value and use the same mutex for the stop decision and the commit.

| When stop takes effect under the lock | Does the callback run? | Outcome |
| --- | --- | --- |
| Before the first check | No | `skipped` |
| After that check, before commit | Yes, it may even start later | `discarded` |
| After commit | Already finished | `committed`, result retained |

Force the often missed middle case. Inside the computation start a separate thread to request stop and wait for it before returning 5. Holding the mutex across the callback would make the worker wait for a requester that needs the same lock. Preserve the two separate critical sections.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <future>
#include <mutex>
#include <vector>

enum class Step { skipped, discarded, committed };

class ChunkLog {
    std::mutex mutex_;
    bool stopped_ = false;
    std::vector<int> results_;
public:
    bool request() {
        std::lock_guard<std::mutex> lock(mutex_);
        const bool first = !stopped_;
        stopped_ = true;
        return first;
    }

    template<class Compute>
    Step process(Compute compute) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopped_) return Step::skipped;
        }
        const int local = compute();
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopped_) return Step::discarded;
        results_.push_back(local);
        return Step::committed;
    }

    std::vector<int> snapshot() {
        std::lock_guard<std::mutex> lock(mutex_);
        return results_;
    }
};

bool run_case() {
    ChunkLog log;
    if (log.process([] { return 3; }) != Step::committed) return false;
    bool first = false;
    auto middle = log.process([&] {
        auto stop = std::async(std::launch::async, [&] { return log.request(); });
        first = stop.get();
        return 5;
    });
    int calls = 0;
    auto late = log.process([&] { ++calls; return 7; });
    if (!first || log.request() || middle != Step::discarded ||
        late != Step::skipped || calls != 0 || log.snapshot() != std::vector<int>{3})
        return false;

    ChunkLog race;
    auto worker = std::async(std::launch::async, [&] {
        return race.process([] { return 11; });
    });
    race.request();
    auto at_stop = race.snapshot();
    Step outcome = worker.get();
    return race.snapshot() == at_stop &&
           (outcome == Step::committed ? at_stop == std::vector<int>{11}
                                       : at_stop.empty());
}

int main() { return !run_case(); }
```

**Trace the log.** If 5 appears, verify that the second check shares its critical section with `push_back`. A nonzero `calls` means late work still ran. The final race admits all three outcomes. It checks that the snapshot taken after stop stays fixed and agrees with the worker's report.

Computations here return normally. Discarding a local result cannot retract a network request already issued by a callback. Such effects need their own commit protocol. Since `request()` does not wait for computations to finish, join all workers before destroying the log or any object a callback references.

## IV. Practice

- 0 - [Persist the request under lock, wake everyone and handle late arrivals.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/15-cooperative-stop/0.cpp)
- 1 - [Recognize the first stop request and distinguish skipped, discarded and committed chunks.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/15-cooperative-stop/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/concurrency/tests/15-cooperative-stop/0.cpp`

```bash
d2x checker concurrency-15-cooperative-stop-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++20 brings jthread and stop_token. Compare [draining shutdown](./08-thread-pool.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
