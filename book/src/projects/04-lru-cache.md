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

## 四、练习代码

- 0 - [用 splice 提升命中节点，更新索引并淘汰最久未访问的键。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/04-lru-cache/0.cpp)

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
