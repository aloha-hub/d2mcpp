// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/33-lambda-vs-bind/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp11/tests/33-lambda-vs-bind/0.cpp
//
// 教学要点:
//   1. lambda 的实参流向可直接读出。
//   2. std::bind 的普通表达式是**立即求值**的, 要延迟必须再包一层 bind。
//   3. 因此 std::bind 在这类场景下既难读又易错 —— 优先 lambda。

import std;
import d2x;


void set_alarm(int hours, int minutes) {
    std::cout << "alarm at " << hours << ":" << minutes << "\n";
}

int now_calls = 0;
int now() { return ++now_calls; }

void log_value(int v) { std::cout << "log " << v << "\n"; }

int main() {

    auto alarm_l = [](int minutes) {
        set_alarm(7, minutes);
    };
    alarm_l(30);
    d2x::check(true, "lambda 版本: 实参直接对应 set_alarm 的第 2 个形参");

    using namespace std::placeholders;
    auto alarm_b = std::bind(set_alarm, 7, _1);
    alarm_b(30);
    d2x::check(true, "bind 版本: 需要读者把 _1 映射回第 2 个形参");

    now_calls = 0;
    auto bound_now = std::bind(log_value, now());
    d2x::check_eq(now_calls, 1, "std::bind 传普通表达式时是立即调用");

    now_calls = 0;
    auto lambda_now = [] { log_value(now()); };
    d2x::check_eq(now_calls, 0, "lambda 定义时不调用 now()");

    lambda_now();
    d2x::check_eq(now_calls, 1, "lambda 调用时才执行 now()");

    now_calls = 0;
    auto bound_lazy = std::bind(log_value, std::bind(now));
    bound_lazy();
    d2x::check_eq(now_calls, 1, "嵌套 bind 之后才是调用时执行");

    return 0;
}
