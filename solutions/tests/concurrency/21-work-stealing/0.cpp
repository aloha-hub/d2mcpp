// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/21-work-stealing/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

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

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
