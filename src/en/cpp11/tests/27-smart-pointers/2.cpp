// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/27-smart-pointers/2.cpp
//
// Exercise/练习: cpp11 | 27 - smart pointers | Pimpl 与 unique_ptr
//
// Tips/提示:
// - Pimpl(Pointer to implementation): 用 `unique_ptr<Impl>` 把实现藏进 .cpp, 头文件只留前置声明
// - 好处: 改实现不触发重编、头文件依赖变少、ABI 更稳定
// - 关键点: 若 Impl 是**不完整类型**, 析构函数必须在 .cpp 里定义(不能在头文件里 `= default`),
//   否则 `unique_ptr` 的删除器在头文件处无法完成 delete
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/memory/unique_ptr
//   - https://en.cppreference.com/w/cpp/language/pimpl
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/27-smart-pointers.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker smart-pointers-2
//

import std;
import d2x;


// 头文件里只前置声明实现类型
struct EngineImpl;

class Car {
public:
    Car();
    ~Car();                                   // 必须在 .cpp 里定义(见 1. 的说明)
    Car(Car&&) noexcept;                      // 同理
    Car& operator=(Car&&) noexcept;

    Car(const Car&) = delete;
    Car& operator=(const Car&) = delete;

    void start() const;
    int  horsepower() const;

private:
    D2X_YOUR_ANSWER impl_;                    // 提示: 指向不完整类型 EngineImpl 的独占指针
};

// 下面是「实现文件」的内容(本课为了单文件演示写在同一文件里)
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

    // 1. 基本使用
    Car c;
    d2x::check_eq(c.horsepower(), 300, "c.horsepower() == 300");

    c.start();

    // 2. 可移动(所有权转移)
    static_assert(std::is_move_constructible_v<Car>, "Car 可移动");

    // 3. 不可拷贝
    static_assert(!std::is_copy_constructible_v<Car>, "Car 不可拷贝(独占实现)");

    Car d = std::move(c);
    d2x::check_eq(d.horsepower(), 300, "移动后 d.horsepower() == 300");

    // 4. 关键性质: 头文件里的 Car 大小与实现无关
    //    sizeof(Car) 只是一个 unique_ptr 的大小(不完整类型下通常等于指针)
    d2x::check(sizeof(Car) <= 2 * sizeof(void*),
               "Car 的大小只包含一个指针(实现细节被隐藏)");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
