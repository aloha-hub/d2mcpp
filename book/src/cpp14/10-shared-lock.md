<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./10-shared-lock.html
[English]: ../en/cpp14/10-shared-lock.html

# 一致快照 - shared_lock

行情接口一次返回版本号和价格。C++14 的 `shared_timed_mutex` 与 `shared_lock` 允许多个读者同时取得一致快照，写者仍独占更新。对应并发书第 3 章与条款 16。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/shared_lock) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/10-shared-lock.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/10-shared-lock/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

即使两个字段各自是原子变量，读完版本号后也可能插入整次更新，拼出不存在的报价。锁的范围由业务不变量决定。这里的不变量是每一对版本和价格来自同一次提交。

## 一、基础用法和场景

读者在共享锁内复制两个数，然后把值带出临界区。`mutable` 允许 const 成员函数锁住互斥量。写者拿独占锁，在同一个临界区完成两项修改。

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <type_traits>
#include <mutex>
#include <shared_mutex>
#include <future>
#include <utility>

class Quote {
    mutable std::shared_timed_mutex gate;
    int version = 0;
    int price = 0;
public:
    void update(int p) {
        std::unique_lock<std::shared_timed_mutex> lock(gate);
        static_assert(std::is_same<decltype(lock),
                      std::unique_lock<std::shared_timed_mutex>>::value,
                      "update requires unique_lock");
        ++version;
        price = p;
    }
    std::pair<int, int> read() const {
        std::shared_lock<std::shared_timed_mutex> lock(gate);
        static_assert(std::is_same<decltype(lock),
                      std::shared_lock<std::shared_timed_mutex>>::value,
                      "read requires shared_lock");
        return {version, price};
    }
};

bool run_case() {
    Quote q;
    q.update(10);
    auto f = std::async(std::launch::async, [&] { return q.read(); });
    q.update(20);
    auto s = f.get();
    return (s == std::make_pair(1, 10) || s == std::make_pair(2, 20))
        && q.read() == std::make_pair(2, 20);
}

int main() { return !run_case(); }
```

**验收**　把两处都改成独占锁，报价仍可能正确，读者却会彼此阻塞。两条类型断言分别验证锁模式，快照检查验证字段配对。

**推演结果**

异步读者可以看到 (1,10) 或 (2,20)，不能看到 (1,20)。主线程自己提交第二次更新，再读一定是 (2,20)。测试同时接受两种合法调度，不假定哪个线程先执行。

## 二、真实案例 - MSVC STL `<shared_mutex>`

[shared_mutex · L215-L218](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/shared_mutex#L215-L218) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    _NODISCARD_LOCK explicit shared_lock(mutex_type& _Mtx)
        : _Pmtx(_STD addressof(_Mtx)), _Owns(true) { // construct with mutex and lock shared
        _Mtx.lock_shared();
    }
```

构造函数调用 `lock_shared`。模板参数提供锁的能力，RAII 对象选择获取方式并在作用域结束时释放。

## 三、注意事项

不要从 `read` 返回受保护字段的引用。若发现缓存缺失，释放共享锁后再拿独占锁，并在锁内复查。竞争者可能已经填好缓存。共享锁有维护成本，短临界区要和普通互斥量做实测比较。

## 四、练习代码

- 0 - [读路径共享，更新独占，保持两个字段在同一把锁下。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/10-shared-lock/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp14/tests/10-shared-lock/0.cpp`

```bash
d2x checker cpp14-10-shared-lock-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++17 增加没有定时接口的 `std::shared_mutex`。并读之前先看[共享数据与不变量](../concurrency/02-shared-data.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
