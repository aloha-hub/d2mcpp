// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/20-hazard-pointers/0.cpp
// Exercise/练习: concurrency | 20-hazard-pointers | Hazard pointers and deferred reclamation
// Tips/提示: Publish the candidate, validate the source again and reclaim only unprotected retired objects.
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/atomic/load
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/20-hazard-pointers.md
// Auto-Checker/自动检测命令: d2x checker concurrency-20-hazard-pointers-0

// 1. Publish the candidate, validate the source again and reclaim only unprotected retired objects.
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
                owner_.hazard_.store(D2X_YOUR_ANSWER);
                const Address checked = D2X_YOUR_ANSWER;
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
                return D2X_YOUR_ANSWER;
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
