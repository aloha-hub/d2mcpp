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

## IV. Practice

- 0 - [Persist the request under lock, wake everyone and handle late arrivals.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/15-cooperative-stop/0.cpp)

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
