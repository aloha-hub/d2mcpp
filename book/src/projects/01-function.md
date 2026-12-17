<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./01-function.html
[English]: ../en/projects/01-function.html

# 手写 Function - 可调用对象与类型擦除

C++11 引入 `std::function`。本项目用 C++17 的 `std::invoke` 和 `if constexpr` 实现一个可复制的签名包装器，让函数指针和带状态的闭包共用调用接口。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/functional/function) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/01-function.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/01-function/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

两个外形一样的 lambda 也可能有不同类型。注册回调的容器只想知道输入和输出，调用方还希望复制回调后能独立累加。

## 一、基础用法和场景

**找出会变化的部分。** `Function<int(int)>` 固定签名，每种目标类型生成一个 `Model<F>`。只有模型能看到 `F`，外层通过 `Base` 的虚函数调用、复制和销毁。

**跟踪一次转发。** `operator()` 接收签名规定的参数，接着按 `A` 转发两次。`A` 为左值引用时引用折叠保留借用，为值类型时可交出局部参数。`void` 分支允许丢弃目标返回值。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

template<class Signature> class Function;

template<class R, class... A>
class Function<R(A...)> {
    struct Base {
        virtual ~Base() = default;
        virtual R call(A&&... args) = 0;
        virtual std::unique_ptr<Base> clone() const = 0;
    };
    template<class F>
    struct Model final : Base {
        F f;
        explicit Model(F target) : f(std::move(target)) {}
        R call(A&&... args) override {
            if constexpr (std::is_void_v<R>)
                std::invoke(f, std::forward<A>(args)...);
            else
                return std::invoke(f, std::forward<A>(args)...);
        }
        std::unique_ptr<Base> clone() const override {
            return std::make_unique<Model>(f);
        }
    };
    std::unique_ptr<Base> target;
public:
    Function() = default;
    template<class F, class T = std::decay_t<F>,
             std::enable_if_t<!std::is_same_v<T, Function>, int> = 0>
    explicit Function(F&& f) {
        static_assert(std::is_copy_constructible_v<T>);
        static_assert(std::is_invocable_r_v<R, T&, A...>);
        static_assert(!std::is_reference_v<R>);
        if constexpr (std::is_pointer_v<T> || std::is_member_pointer_v<T>)
            if (f == nullptr) return;
        target = std::make_unique<Model<T>>(std::forward<F>(f));
    }
    Function(const Function& other)
        : target(other.target ? other.target->clone() : nullptr) {}
    Function(Function&&) noexcept = default;
    Function& operator=(Function other) noexcept {
        target.swap(other.target);
        return *this;
    }
    R operator()(A... args) const {
        if (!target) throw std::bad_function_call{};
        return target->call(std::forward<A>(args)...);
    }
};

int twice(int x) { return 2 * x; }

bool run_case() {
    Function<int(int)> counter([sum = 0](int n) mutable { return sum += n; });
    if (counter(2) != 2) return false;
    auto copy = counter;
    if (copy(3) != 5 || counter(4) != 6) return false;
    copy = Function<int(int)>(&twice);
    auto moved = std::move(copy);
    int total = 0;
    Function<void(std::unique_ptr<int>)> add(
        [&](std::unique_ptr<int> p) { return total += *p; });
    add(std::make_unique<int>(7));
    if (total != 7 || moved(4) != 8) return false;
    try { (void)copy(1); }
    catch (const std::bad_function_call&) { return true; }
    return false;
}

int main() { return !run_case(); }
```

**推演结果**

计数器先到 2，再复制。副本加 3 得 5，原件加 4 得 6。若把模型指针改成共享，第二次会得到 9。最后将函数指针移交给 `moved`，调用空壳触发 `bad_function_call`。

## 二、真实案例 - MSVC STL `<functional>`

[functional · L846-L853](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/functional#L846-L853) （有删节，宏和内部名称沿用仓库快照）。

```cpp
template <class _Rx, class... _Types>
class __declspec(novtable) _Func_base { // abstract base for implementation types
public:
    virtual _Func_base* _Copy(void*) const                 = 0;
    virtual _Func_base* _Move(void*) noexcept              = 0;
    virtual _Rx _Do_call(_Types&&...)                      = 0;
    virtual const type_info& _Target_type() const noexcept = 0;
    virtual void _Delete_this(bool) noexcept               = 0;
```

`_Copy` 和 `_Do_call` 对应我们的 `clone` 和 `call`。库接口还接受目标存储地址，便于安排对象的存放位置。

## 三、注意事项

转发构造函数排除本类，否则可抢走非常量左值的复制。示例每个非空目标分配一次，要求目标可复制且可从右值构造，只支持值或 `void` 返回。复制引用捕获仍然借用原对象，调用前要检查生命周期。

## 进阶实验 · 第二个回调复制失败时怎么办？

开始和结束回调必须来自同一版配置。逐一赋值时，如果 `open` 已替换而 `close` 复制失败，下次调用会把新旧两版拼起来。即使每个包装器单独赋值都能提供强异常保证，两个赋值连在一起仍会留下这个缺口。

### 让失败发生在指定位置

用 `std::function` 扮演上面的包装器，便于单独检验调用方。计数器按值保存进度，按引用借用两个故障开关。只在构造完两套回调后打开开关，这样异常一定来自替换时的复制。

1. 先构造局部对象 `next`。成员按声明顺序复制，若第二项抛出，C++ 会自动销毁第一项已完成的副本。
2. 两个副本都就绪后，调用两次不抛异常的 `swap`。旧回调随局部对象一起析构。整个替换函数仍可能在第一步抛出。
3. 失败后调用两个旧回调，观察它们能否在原进度上继续。只检查包装器是否非空无法识别版本混用。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <functional>
#include <utility>

struct CopyError {};
struct Counter {
    int value;
    bool& fail;
    Counter(int start, bool& flag) : value(start), fail(flag) {}
    Counter(const Counter& rhs) : value(rhs.value), fail(rhs.fail) {
        if (fail) throw CopyError{};
    }
    int operator()() { return ++value; }
};

struct Hooks {
    std::function<int()> open, close;

    void replace(const Hooks& source) {
        Hooks next = source;  // both copies may throw
        open.swap(next.open);
        close.swap(next.close);
    }
};

bool run_case() {
    bool first = false, second = false;
    Hooks active{Counter(0, first), Counter(10, second)};
    Hooks proposed{Counter(20, first), Counter(30, second)};
    if (active.open() != 1 || active.close() != 11) return false;

    second = true;  // copy of the first target succeeds
    try { active.replace(proposed); return false; }
    catch (const CopyError&) {}
    if (active.open() != 2 || active.close() != 12) return false;

    second = false;
    first = true;
    try { active.replace(proposed); return false; }
    catch (const CopyError&) {}
    if (active.open() != 3 || active.close() != 13) return false;

    first = false;
    active.replace(proposed);
    active.replace(active);
    if (active.open() != 21 || active.close() != 31) return false;
    if (proposed.open() != 21 || proposed.close() != 31) return false;
    active.replace(Hooks{});
    if (active.open || active.close) return false;
    try { (void)active.open(); }
    catch (const std::bad_function_call&) { return true; }
    return false;
}

int main() { return !run_case(); }
```

失败两次后，旧回调应依次给出 `(2, 12)`、`(3, 13)`。若改回逐个赋值，第一次就会看到 `(21, 12)`。成功替换并自替换后，两套回调各自首次返回 `(21, 31)`，说明只有故障开关共享。最后测试空配置会移除两项。

回看上文 `operator=(Function other) noexcept`。复制实参以初始化按值形参可能在进入函数体之前抛出，函数体只负责交换。这里保证的是单线程下替换失败后原配置不变。并发读取还要同步，回调复制构造函数对外部对象的副作用也无法自动撤销。

## 四、练习代码

- 0 - [实现模型调用和克隆，让包装器复制独立状态并转发参数。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/01-function/0.cpp)
- 1 - [先复制整组回调，再用两次不抛异常的交换完成替换。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/01-function/1.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/01-function/0.cpp`

```bash
d2x checker projects-01-function-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对照 [C++17 的 invoke](../cpp17/15-apply-invoke.md)。C++23 提供 `std::move_only_function`。试着删除克隆接口并禁用复制，再封装捕获 `unique_ptr` 的闭包。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
