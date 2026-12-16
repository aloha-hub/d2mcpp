// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/20-hazard-pointers/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

class Snapshot {
    using Address = std::uintptr_t;
    std::unique_ptr<int> live_;
    std::vector<std::unique_ptr<int>> retired_;
    std::atomic<Address> source_;
    std::atomic<Address> hazard_{reinterpret_cast<Address>(static_cast<int*>(nullptr))};
public:
    explicit Snapshot(int value)
        : live_(new int(value)), source_(reinterpret_cast<Address>(live_.get())) {}

    class Guard {
        Snapshot& owner_;
        int* ptr_;
    public:
        explicit Guard(Snapshot& owner) : owner_(owner) {
            for (;;) {
                const Address candidate = owner_.source_.load();
                owner_.hazard_.store(candidate);
                const Address checked = owner_.source_.load();
                if (checked == candidate) {
                    ptr_ = reinterpret_cast<int*>(checked);
                    return;
                }
            }
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        int read() const { return *ptr_; }
        ~Guard() {
            owner_.hazard_.store(reinterpret_cast<Address>(static_cast<int*>(nullptr)));
        }
    };

    void replace(int value) {
        std::unique_ptr<int> fresh(new int(value));
        retired_.push_back(std::move(live_));
        live_ = std::move(fresh);
        source_.store(reinterpret_cast<Address>(live_.get()));
    }

    std::size_t scan() {
        const Address pinned = hazard_.load();
        const auto before = retired_.size();
        auto end = std::remove_if(retired_.begin(), retired_.end(),
            [pinned](const std::unique_ptr<int>& p) {
                return reinterpret_cast<Address>(p.get()) != pinned;
            });
        retired_.erase(end, retired_.end());
        return before - retired_.size();
    }
};

bool run_case() {
    Snapshot data(7);
    {
        Snapshot::Guard reader(data);
        auto writer = std::async(std::launch::async, [&] {
            data.replace(8);
            data.replace(9);
            return data.scan();
        });
        if (writer.get() != 1 || reader.read() != 7) return false;
    }
    if (data.scan() != 1 || data.scan() != 0) return false;
    Snapshot::Guard latest(data);
    return latest.read() == 9;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
