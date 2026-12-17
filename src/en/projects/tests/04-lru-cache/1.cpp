// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/04-lru-cache/1.cpp
// Exercise/练习: projects | 04-lru-cache | Preserve recency when replacement fails
// Tips/提示: Construct a replacement node, redirect the index and roll back a failed new-key insertion.
// Docs/文档: https://en.cppreference.com/w/cpp/container/list/emplace_front
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/04-lru-cache.md
// Auto-Checker/自动检测命令: d2x checker projects-04-lru-cache-1

// 1. Construct a replacement node, redirect the index and roll back a failed new-key insertion.
import std;
import d2x;

struct CopyError {};
struct IndexError {};
struct Value {
    int n;
    explicit Value(int x) : n(x) {}
    Value(const Value& rhs) : n(rhs.n) {
        if (n < 0) throw CopyError{};
    }
    Value& operator=(const Value&) = delete;
};

class Cache {
    using Rows = std::list<std::pair<int, Value>>;
    Rows recent;
    std::unordered_map<int, Rows::iterator> index;
public:
    Cache() = default;
    Cache(const Cache&) = delete;
    Cache& operator=(const Cache&) = delete;

    void put(int key, const Value& value, bool fail_index = false) {
        auto found = index.find(key);
        recent.emplace_front(key, value);  // old node still intact
        if (found != index.end()) {
            auto old = std::exchange(found->second, D2X_YOUR_ANSWER);
            recent.erase(D2X_YOUR_ANSWER);
            return;
        }
        try {
            if (fail_index) throw IndexError{};
            index.emplace(key, recent.begin());
        } catch (...) {
            D2X_YOUR_ANSWER;
            throw;
        }
        if (recent.size() > 2) {
            index.erase(D2X_YOUR_ANSWER);
            recent.pop_back();
        }
    }

    bool matches(int a, int x, int b, int y) const {
        if (recent.size() != 2 || index.size() != 2) return false;
        if (recent.front().first != a || recent.back().first != b) return false;
        auto first = index.find(a), last = index.find(b);
        return first != index.end() && last != index.end()
            && first->second == recent.begin() && last->second == std::prev(recent.end())
            && recent.front().second.n == x && recent.back().second.n == y;
    }
};

bool run_case() {
    Cache c;
    c.put(1, Value(10));
    c.put(2, Value(20));
    try { c.put(1, Value(-1)); return false; }
    catch (const CopyError&) {}
    if (!c.matches(2, 20, 1, 10)) return false;
    try { c.put(3, Value(30), true); return false; }
    catch (const IndexError&) {}
    if (!c.matches(2, 20, 1, 10)) return false;
    c.put(1, Value(11));
    if (!c.matches(1, 11, 2, 20)) return false;
    c.put(3, Value(30));
    return c.matches(3, 30, 1, 11);
}

int main() {
    d2x::check(run_case(), "failed cache writes must preserve index, order and values");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
