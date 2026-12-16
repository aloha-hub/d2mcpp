// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/projects/tests/00-smart-pointer/0.cpp
// Exercise/练习: projects | 00-smart-pointer | 手写智能指针 - 共享所有权与 RAII
// Tips/提示: 补全复制计数、移动清空、赋值交换和最后一次释放。
// Docs/文档: https://en.cppreference.com/w/cpp/memory/shared_ptr
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/00-smart-pointer.md
// Auto-Checker/自动检测命令: d2x checker projects-00-smart-pointer-0

// 1. 补全复制计数、移动清空、赋值交换和最后一次释放。
import std;
import d2x;

template<class T>
class Shared {
    struct Block {
        std::size_t owners = 1;
        T object;

        template<class... A>
        explicit Block(A&&... args) : object(std::forward<A>(args)...) {}
    };
    Block* block = nullptr;
    explicit Shared(Block* p) noexcept : block(p) {}
public:
    Shared() = default;

    template<class... A>
    static Shared make(A&&... args) {
        return Shared(new Block(std::forward<A>(args)...));
    }
    Shared(const Shared& other) noexcept : block(other.block) {
        if (block) D2X_YOUR_ANSWER;
    }
    Shared(Shared&& other) noexcept
        : block(D2X_YOUR_ANSWER) {}

    Shared& operator=(Shared other) noexcept {
        D2X_YOUR_ANSWER;
        return *this;
    }
    ~Shared() {
        if (block && D2X_YOUR_ANSWER) delete block;
    }
    void reset() noexcept { *this = Shared{}; }
    std::size_t use_count() const noexcept { return block ? block->owners : 0; }
    T* get() const noexcept { return block ? std::addressof(block->object) : nullptr; }
    T& operator*() const noexcept { return *get(); }
    T* operator->() const noexcept { return get(); }
};

struct Probe {
    int& destroyed;
    int value = 0;
    explicit Probe(int& counter) : destroyed(counter) {}
    Probe(const Probe&) = delete;
    ~Probe() { ++destroyed; }
};

bool run_case() {
    int destroyed = 0;
    {
        auto a = Shared<Probe>::make(destroyed);
        auto b = a;
        auto c = std::move(b);
        if (b.get() || b.use_count() || a.use_count() != 2) return false;
        c->value = 9;
        auto& alias = a;
        a = alias;
        if (a.get() != c.get() || (*a).value != 9 || c.use_count() != 2) return false;
        auto d = Shared<Probe>::make(destroyed);
        d = a;
        if (destroyed != 1 || a.use_count() != 3) return false;
        d.reset();
        b = std::move(c);
        a.reset();
        if (c.get() || b.use_count() != 1 || destroyed != 1) return false;
    }
    return destroyed == 2;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
