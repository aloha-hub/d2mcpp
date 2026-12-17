// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/20-hazard-pointers/1.cpp
// Exercise/练习: concurrency | 20-hazard-pointers | Two readers share a retirement list
// Tips/提示: Recheck the candidate, clear only owned slots and retain every ID protected by either reader.
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/atomic/load
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/20-hazard-pointers.md
// Auto-Checker/自动检测命令: d2x checker concurrency-20-hazard-pointers-1

// 1. Recheck the candidate, clear only owned slots and retain every ID protected by either reader.
import std;
import d2x;

class Pins {
    std::atomic<unsigned> source_{1}, first_{0}, second_{0};
    std::set<unsigned> retired_;
public:
    unsigned candidate() const { return source_.load(); }

    class Guard {
        std::atomic<unsigned>& slot_;
        bool active_ = false;
    public:
        Guard(Pins& pins, bool second, unsigned id)
            : slot_(second ? pins.second_ : pins.first_) {
            unsigned empty = 0;
            if (!id || !slot_.compare_exchange_strong(empty, id)) return;
            if (D2X_YOUR_ANSWER) active_ = true;
            else D2X_YOUR_ANSWER;
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        bool active() const { return active_; }
        ~Guard() { if (D2X_YOUR_ANSWER) slot_.store(0); }
    };

    void replace(unsigned fresh) {
        retired_.insert(candidate());
        source_.store(fresh);
    }

    std::set<unsigned> scan() {
        const unsigned a = first_.load(), b = second_.load();
        std::set<unsigned> freed;
        for (unsigned id : retired_)
            if (D2X_YOUR_ANSWER) freed.insert(id);
        for (unsigned id : freed) retired_.erase(id);
        return freed;
    }
};

bool run_case() {
    using Guard = Pins::Guard;
    using IDs = std::set<unsigned>;
    Pins p;
    const unsigned stale = p.candidate();
    {
        Guard a(p, false, stale);
        if (!a.active()) return false;
        {
            Guard duplicate(p, false, stale);
            if (duplicate.active()) return false;
        }
        p.replace(2);
        Guard late(p, true, stale);
        if (late.active()) return false;
        {
            Guard b(p, true, p.candidate());
            if (!b.active()) return false;
            auto writer = std::async(std::launch::async, [&] {
                p.replace(3);
                p.replace(4);
                return p.scan();
            });
            if (writer.get() != IDs{3}) return false;
        }
        if (p.scan() != IDs{2}) return false;
    }
    if (p.scan() != IDs{1} || !p.scan().empty()) return false;
    {
        Guard left(p, false, 4);
        {
            Guard right(p, true, 4);
            if (!left.active() || !right.active()) return false;
            p.replace(5);
        }
        if (!p.scan().empty()) return false;
    }
    return p.scan() == IDs{4};
}

int main() {
    d2x::check(run_case(), "reject stale pins, preserve occupied slots and reclaim only after the last release");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
