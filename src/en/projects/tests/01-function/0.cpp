// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/01-function/0.cpp
// Exercise/练习: projects | 01-function | Build Function with callable type erasure
// Tips/提示: Implement invocation and cloning, copy independent state and forward arguments.
// Docs/文档: https://en.cppreference.com/w/cpp/utility/functional/function
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/01-function.md
// Auto-Checker/自动检测命令: d2x checker projects-01-function-0

// 1. Implement invocation and cloning, copy independent state and forward arguments.
import std;
import d2x;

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
                return D2X_YOUR_ANSWER;
        }
        std::unique_ptr<Base> clone() const override {
            return D2X_YOUR_ANSWER;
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
        : target(other.target ? D2X_YOUR_ANSWER : nullptr) {}
    Function(Function&&) noexcept = default;
    Function& operator=(Function other) noexcept {
        target.swap(other.target);
        return *this;
    }
    R operator()(A... args) const {
        if (!target) throw std::bad_function_call{};
        return D2X_YOUR_ANSWER;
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

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
