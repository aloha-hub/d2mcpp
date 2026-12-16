<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/01-function.html
[English]: ./01-function.html

# Build Function with callable type erasure

C++11 introduced `std::function`. Use C++17 `std::invoke` and `if constexpr` to build a copyable wrapper for function pointers and stateful closures with the same signature.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/functional/function) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/01-function.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/01-function/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Even two identical-looking lambdas can have different types. A callback registry needs only the inputs and output. Clients also want copied counters to accumulate independently.

## I. Basic usage and scenarios

**Identify what varies.** `Function<int(int)>` fixes the signature and each target gets a `Model<F>`. Only the model sees `F`. The wrapper calls, copies and destroys through the virtual interface of `Base`.

**Follow one argument.** `operator()` receives the declared parameters, then forwards according to `A` twice. Reference collapsing preserves lvalue references. Value parameters can give up their local copy. The `void` branch can discard a target's result.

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

**Trace the result**

Copy the counter at 2. Adding 3 to the copy yields 5 and adding 4 to the original yields 6. Sharing the model would give 9 on the second call. Finally move the function pointer into `moved` and check that calling the emptied wrapper throws `bad_function_call`.

## II. Real-world case - MSVC STL `<functional>`

[functional · L846-L853](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/functional#L846-L853) (abridged, with internal macros and names from the repository snapshot).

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

`_Copy` and `_Do_call` play the roles of `clone` and `call`. The library can also pass a storage address to control where it constructs the copy.

## III. Caveats

Exclude the wrapper itself from the forwarding constructor to preserve copy construction from mutable lvalues. Each nonempty target needs an allocation. Targets must be copyable and constructible from an rvalue. Only value and `void` results are supported. Copying a reference capture still borrows the original object. Check its lifetime.

## IV. Practice

- 0 - [Implement invocation and cloning, copy independent state and forward arguments.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/01-function/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/01-function/0.cpp`

```bash
d2x checker projects-01-function-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Revisit [C++17 invoke](../cpp17/15-apply-invoke.md). C++23 added `std::move_only_function`. Remove cloning, disable copying and try storing a closure that owns a `unique_ptr`.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
