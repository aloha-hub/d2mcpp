// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/27-smart-pointers/2.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/27-smart-pointers/2.cpp
//
// 教学要点:
//   1. Pimpl 用 unique_ptr<Impl> 持有实现, 头文件不含 Impl 定义。
//   2. Impl 不完整时, 析构/移动操作必须在 .cpp 中定义(= default 也要放在那里)。
//   3. 于是 Car 的布局与实现彻底解耦, 改实现不必重编使用方。

import std;
import d2x;


struct EngineImpl;

class Car {
public:
    Car();
    ~Car();
    Car(Car&&) noexcept;
    Car& operator=(Car&&) noexcept;

    Car(const Car&) = delete;
    Car& operator=(const Car&) = delete;

    void start() const;
    int  horsepower() const;

private:
    std::unique_ptr<EngineImpl> impl_;
};

struct EngineImpl {
    int hp = 300;
    bool running = false;
};

Car::Car() : impl_(std::make_unique<EngineImpl>()) {}
Car::~Car() = default;
Car::Car(Car&&) noexcept = default;
Car& Car::operator=(Car&&) noexcept = default;

void Car::start() const {
    impl_->running = true;
}

int Car::horsepower() const {
    return impl_->hp;
}

int main() {

    Car c;
    d2x::check_eq(c.horsepower(), 300, "c.horsepower() == 300");

    c.start();

    static_assert(std::is_move_constructible_v<Car>, "Car 可移动");
    static_assert(!std::is_copy_constructible_v<Car>, "Car 不可拷贝(独占实现)");

    Car d = std::move(c);
    d2x::check_eq(d.horsepower(), 300, "移动后 d.horsepower() == 300");

    d2x::check(sizeof(Car) <= 2 * sizeof(void*),
               "Car 的大小只包含一个指针(实现细节被隐藏)");

    return 0;
}
