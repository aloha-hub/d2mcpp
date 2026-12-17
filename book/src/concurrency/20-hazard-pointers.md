<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./20-hazard-pointers.html
[English]: ../en/concurrency/20-hazard-pointers.html

# 危险指针与延迟回收 - hazard pointers

用 C++11 原子操作和 RAII 演示原书第 7 章的危险指针协议。一个读者持有快照时，一个写者可以替换当前值并回收其他旧值。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/load) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/20-hazard-pointers.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/20-hazard-pointers/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

只读一次共享地址就解引用，写者可能在两步之间释放对象。单独公布危险指针也不够，公布之前写者可能已经扫描完毕。

## 一、基础用法和场景

1. 读者加载候选地址，写入独占的保护槽，然后重新加载来源。两次不同就重试，成功后才允许解引用。作用域结束时 `Guard` 清槽。
2. 写者保留旧对象的所有权并发布新地址。`replace` 和 `scan` 由同一写者串行调用，扫描只删除退休列表中未受保护的对象。
3. 这里所有相关原子操作采用顺序一致序。若复核仍看见旧对象，保护槽的公布先于移除和扫描。若扫描赶在公布之前，复核必须重新确认当前发布的对象。

示例要求平台提供 `std::uintptr_t`。候选地址先作为整数保存，复核成功后才从第二次加载的值恢复指针，避免在窗口期操作可能已经失效的指针。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <future>
#include <memory>
#include <utility>
#include <vector>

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

int main() { return !run_case(); }
```

**推演结果**

读者保护 7，写者依次发布 8 和 9。第一次扫描只能删除 8。读者仍读到 7，离开作用域后第二次扫描才能删除 7。第三次扫描没有遗留对象。新读者取到 9。

## 二、真实案例 - MSVC STL `<memory>`

[memory · L1181-L1192](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L1181-L1192) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    void _Decref() noexcept { // decrement use count
        if (_MT_DECR(_Uses) == 0) {
            _Destroy();
            _Decwref();
        }
    }

    void _Decwref() noexcept { // decrement weak reference count
        if (_MT_DECR(_Weaks) == 0) {
            _Delete_this();
        }
    }
```

`shared_ptr` 的另一种方案用计数决定何时销毁对象及控制块。危险指针将判断工作交给扫描者。这里引用的是实现中的计数路径，内部名字可忽略。

## 三、注意事项

只允许一个活动的 `Guard`，包括同一线程内的嵌套。多个读者要各自占用保护槽，扫描者要检查全部槽。保护对象的寿命不保证内容可并发修改，也不能阻止同一活节点被重新插入。销毁容器前必须结束所有访问。

## 进阶实验 · 两个读者如何共享退休列表

先把真实地址换成永不复用的正整数。0 表示空槽，`scan` 返回此刻允许释放的编号集合，误删会表现为集合不匹配。这样可以安全地练习错误交错。每个读者选一个固定的槽，构造守卫时用 CAS 试占空槽，失败者不能碰原有读者的记录。

| 动作 | 槽 0 | 槽 1 | 扫描可释放 |
| --- | --- | --- | --- |
| A 保护 1，写者发布 2 | 1 | 空 | 无 |
| B 迟到，尝试保护旧的 1，复核失败 | 1 | 空 | 无 |
| B 改为保护 2，写者发布 3 再发布 4 | 1 | 2 | 3 |
| B 退出 | 1 | 空 | 2 |
| A 退出 | 空 | 空 | 1 |

判断能否删除时先说出量词。只要**存在**一个槽保护这个编号就要保留它，删除要求**所有**槽都不匹配。最后让两个槽同时指向 4，验证只清掉一个槽时保护仍在。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>
#include <set>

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
            if (pins.candidate() == id) active_ = true;
            else slot_.store(0);
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        bool active() const { return active_; }
        ~Guard() { if (active_) slot_.store(0); }
    };

    void replace(unsigned fresh) {
        retired_.insert(candidate());
        source_.store(fresh);
    }

    std::set<unsigned> scan() {
        const unsigned a = first_.load(), b = second_.load();
        std::set<unsigned> freed;
        for (unsigned id : retired_)
            if (id != a && id != b) freed.insert(id);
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

int main() { return !run_case(); }
```

**按首个异常集合定位。** 第一次扫描若多出 1，可能是申请同槽失败的守卫析构时清掉了 A 的记录。B 若无法再次申请槽 1，先看复核失败时有没有立即撤销发布。此时 `late` 还活着，等到析构才撤销会太晚。

这里每次只试一次，失败后由调用者重新读源。每个有效守卫保持在同一槽，直到最后一次访问之后才清除。默认顺序一致序下，若读者复核成功后源才被替换，后续扫描就能看到尚未撤销的保护。两个槽无需同时读取，但禁止在保护中途迁槽。写者串行操作退休列表，`get()` 之后才交回写权限。

## 四、练习代码

- 0 - [先公布候选地址，再复核来源，让扫描只删除未受保护的退休对象。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/20-hazard-pointers/0.cpp)
- 1 - [复核候选编号，按槽的所有权清理，并保留任一读者仍在保护的编号。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/20-hazard-pointers/1.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/20-hazard-pointers/0.cpp`

```bash
d2x checker concurrency-20-hazard-pointers-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

这是 C++11 的教学实现。C++26 的[标准危险指针接口](https://eel.is/c++draft/saferecl.hp)提供保护和退休操作。对照[版本标记](./19-aba-reclamation.md)区分逻辑 ABA 和释放后访问。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
