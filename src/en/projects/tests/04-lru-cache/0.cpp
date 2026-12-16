// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/04-lru-cache/0.cpp
// Exercise/练习: projects | 04-lru-cache | Build a concurrent LRU cache with bounded eviction
// Tips/提示: Promote hits with splice, maintain the index and evict the least recently used key.
// Docs/文档: https://en.cppreference.com/w/cpp/container/list/splice
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/04-lru-cache.md
// Auto-Checker/自动检测命令: d2x checker projects-04-lru-cache-0

// 1. Promote hits with splice, maintain the index and evict the least recently used key.
import std;
import d2x;

class LruCache {
    using Entries = std::list<std::pair<int, int>>;
    const std::size_t capacity;
    Entries recent;
    std::unordered_map<int, Entries::iterator> index;
    mutable std::shared_mutex mutex;

    void promote(Entries::iterator it) {
        D2X_YOUR_ANSWER;
    }
public:
    explicit LruCache(std::size_t n) : capacity(n) {}

    std::optional<int> peek(int key) const {
        std::shared_lock lock(mutex);
        auto found = index.find(key);
        if (found == index.end()) return std::nullopt;
        return found->second->second;
    }
    std::optional<int> get(int key) {
        std::lock_guard lock(mutex);
        auto found = index.find(key);
        if (found == index.end()) return std::nullopt;
        promote(found->second);
        return found->second->second;
    }
    void put(int key, int value) {
        std::lock_guard lock(mutex);
        if (!capacity) return;
        if (auto found = index.find(key); found != index.end()) {
            found->second->second = value;
            D2X_YOUR_ANSWER;
            return;
        }
        recent.emplace_front(key, value);
        try {
            index.emplace(key, D2X_YOUR_ANSWER);
        } catch (...) {
            recent.pop_front();
            throw;
        }
        if (recent.size() > capacity) {
            index.erase(D2X_YOUR_ANSWER);
            recent.pop_back();
        }
    }
};

bool run_case() {
    LruCache disabled(0);
    disabled.put(1, 10);
    if (disabled.get(1)) return false;
    LruCache cache(2);
    cache.put(1, 10);
    cache.put(2, 20);
    auto saved = cache.get(1);
    if (cache.peek(2) != 20) return false;
    cache.put(3, 30);
    if (cache.peek(2)) return false;
    if (cache.get(2) || saved != 10) return false;
    cache.put(1, 11);
    cache.put(4, 40);
    if (cache.get(3) || cache.get(1) != 11 || saved != 10) return false;

    auto update = [&](int key) {
        for (int i = 0; i < 100; ++i) {
            cache.put(key, i);
            if (cache.peek(key) != i || cache.get(key) != i) return false;
        }
        return true;
    };
    auto first = std::async(std::launch::async, update, 1);
    auto second = std::async(std::launch::async, update, 4);
    return first.get() && second.get() && cache.get(1) == 99 && cache.get(4) == 99;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
