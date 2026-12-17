<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./04-lru-cache.html
[English]: ../en/projects/04-lru-cache.html

# 并发 LRU 缓存 - 索引、访问顺序与淘汰

用链表和哈希表实现固定容量的最近最少使用缓存。C++11 的互斥量保护两个容器，C++17 的 `optional` 区分未命中和命中值 0。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/list/splice) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/04-lru-cache.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/04-lru-cache/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

容量为 2 时，先写入 1、2，再读取 1。新键 3 到来时应该淘汰 2。读取也会改变淘汰决定，若两个线程都拿读锁来更新顺序，链表便失去保护。

## 一、基础用法和场景

**画出不变量。** 从表头到表尾依次是最近到最久未访问的节点。索引中每个键只对应一个节点，节点也都有索引。每次操作在释放锁前恢复这两个条件和容量上限。

**决定更新顺序。** 命中和覆盖用同表 `splice` 移动节点，迭代器保持有效。新键先建节点，再建索引，若后者抛异常就回滚新节点。都成功后才淘汰旧键。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <future>
#include <list>
#include <mutex>
#include <shared_mutex>
#include <optional>
#include <unordered_map>
#include <utility>

class LruCache {
    using Entries = std::list<std::pair<int, int>>;
    const std::size_t capacity;
    Entries recent;
    std::unordered_map<int, Entries::iterator> index;
    mutable std::shared_mutex mutex;

    void promote(Entries::iterator it) {
        recent.splice(recent.begin(), recent, it);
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
            promote(found->second);
            return;
        }
        recent.emplace_front(key, value);
        try {
            index.emplace(key, recent.begin());
        } catch (...) {
            recent.pop_front();
            throw;
        }
        if (recent.size() > capacity) {
            index.erase(recent.back().first);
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

int main() { return !run_case(); }
```

**推演结果**

按最近到最久排列，读取 1 后是 [1, 2]，写 3 后是 [3, 1]，覆盖 1 后是 [1, 3]，写 4 后是 [4, 1]。`saved` 是值副本，始终为 10。两个异步任务各写一个已有键，结束时二者均为 99，无须假定谁最后获得锁。

## 二、真实案例 - MSVC STL `<list>`

[list · L1559-L1563](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/list#L1559-L1563) （有删节，宏和内部名称沿用仓库快照）。

```cpp
        const auto _ULast = _UFirst->_Next;
        if (this != _STD addressof(_Right) || (_UWhere != _UFirst && _UWhere != _ULast)) {
            _Splice(_UWhere, _Right, _UFirst, _ULast, 1);
        }
    }
```

同一链表中，节点已在目标位置或紧邻插入点时可以跳过重连。反复访问表头是常见情况，代码无需另写分支。

## 三、注意事项

零容量永远未命中。接口在锁内复制整数，避免解锁后暴露可能被淘汰的引用。哈希操作平均常数时间，碰撞时可能线性退化。只观察值的 `peek` 使用共享锁，调整访问顺序的 `get` 与写入都使用独占锁，测试覆盖一种并发负载，无法证明所有交错都安全。

## 进阶实验 · 让失败的覆盖操作保持原顺序

把整数换成复制可能失败、禁止赋值的值对象。若先把命中键提到表头，再尝试重建值，即使能找回原值，访问顺序也已经改变。这里要求失败后再次插入时，仍会淘汰原本最久未用的键。

### 给每一步找出可以撤销的操作

只取上例独占锁内的操作，单线程运行，容量固定为 2。`Value(-1)` 本身可以构造，复制它才抛出异常。另一个开关把故障精确放在新节点已经建立、索引仍未写入的位置。

| 路径 | 暂时的链表，从新到旧 | 下一步 |
|---|---|---|
| 覆盖 1 时复制失败 | [2, 1] | 链表插入本身保证失败无影响 |
| 新键 3 无法建立索引 | [3, 2, 1] | 移除表头并重新抛出 |
| 成功覆盖 1 | [1 新, 2, 1 旧] | 索引改指表头，再移除旧节点 |
| 重试插入 3 | [3, 1, 2] | 建好索引后再淘汰 2 |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <iterator>
#include <list>
#include <unordered_map>
#include <utility>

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
            auto old = std::exchange(found->second, recent.begin());
            recent.erase(old);
            return;
        }
        try {
            if (fail_index) throw IndexError{};
            index.emplace(key, recent.begin());
        } catch (...) {
            recent.pop_front();
            throw;
        }
        if (recent.size() > 2) {
            index.erase(recent.back().first);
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

int main() { return !run_case(); }
```

**检查双向对应关系。** `matches` 同时核对两个容器的长度、节点顺序、值以及索引指向的位置。只用 `get` 验证会在检查时修改顺序，掩盖错误。默认复制缓存也会把迭代器复制成指向原链表的迭代器，因此本例禁用复制。

覆盖路径的 `exchange` 同时取出旧迭代器和写入新迭代器。新键路径中，哈希表扩容可能使表内迭代器失效，所以 `emplace` 后不再使用 `found`。本例使用整数键及默认哈希，假设析构和提交阶段的操作不抛异常。换成可抛异常的自定义哈希时，要重新检查插入和淘汰的异常保证。

## 四、练习代码

- 0 - [用 splice 提升命中节点，更新索引并淘汰最久未访问的键。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/04-lru-cache/0.cpp)
- 1 - [先构造替代节点，重定向索引，在新键建索引失败时回滚。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/04-lru-cache/1.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/04-lru-cache/0.cpp`

```bash
d2x checker projects-04-lru-cache-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

复习[共享数据](../concurrency/02-shared-data.md)。对照实验把 `peek(2)` 换成 `get(2)`，插入 3 时淘汰的键将从 2 变成 1。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
