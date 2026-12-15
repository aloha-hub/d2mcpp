// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// TODO(translation): 本文件为英文版占位, 代码与中文版完全一致, 注释待翻译。
// 翻译时只改注释文字, 代码必须逐字保持相同(见 .agents/skills/d2mcpp-authoring/SKILL.md)。
// file: src/en/cpp11/tests/33-lambda-vs-bind/0.cpp
//
// Exercise/练习: cpp11 | 33 - lambda vs bind | 优先 lambda 而非 std::bind
//
// Tips/提示:
// - lambda 里调用就是普通函数调用, 一眼能看出「哪个实参传给谁」
// - `std::bind` 用占位符 `_1` / `_2` 重排参数, 读者必须在脑内做一次映射
// - `std::bind` 会**立即求值**普通表达式(不是延迟到调用时); 要延迟必须嵌套 `std::bind`
// - `std::bind` 的返回值类型无法写出, 且重载/模板实参常需显式转换
//
// Docs/文档:
//   - https://en.cppreference.com/w/cpp/utility/functional/bind
//   - https://en.cppreference.com/w/cpp/language/lambda
//   - https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/33-lambda-vs-bind.md
//
// 练习交流讨论: http://forum.d2learn.org/category/20
//
// Auto-Checker/自动检测命令:
//
//   d2x checker lambda-vs-bind
//

import std;
import d2x;


void set_alarm(int hours, int minutes) {
    std::cout << "alarm at " << hours << ":" << minutes << "\n";
}

// 用一个计数器观察「求值时机」
int now_calls = 0;
int now() { return ++now_calls; }

void log_value(int v) { std::cout << "log " << v << "\n"; }

int main() {

    // 1. lambda: 参数流向一目了然
    auto alarm_l = [](int minutes) {
        set_alarm(7, minutes);       // 7 小时, minutes 分钟
    };
    alarm_l(30);
    d2x::check(true, "lambda 版本: 实参直接对应 set_alarm 的第 2 个形参");

    // 2. bind: 占位符 _1 表示「调用时传入的第一个实参」
    using namespace std::placeholders;
    auto alarm_b = std::bind(set_alarm, 7, _1);
    alarm_b(30);
    d2x::check(true, "bind 版本: 需要读者把 _1 映射回第 2 个形参");

    // 3. 关键差异: bind 会立即求值普通表达式
    now_calls = 0;
    auto bound_now = std::bind(log_value, now());   // now() 在这里就被调用了!
    d2x::check_eq(now_calls, D2X_YOUR_ANSWER,
                  "std::bind 传普通表达式时, now() 是被立即调用还是调用时调用?");

    // 4. lambda 是延迟求值: 直到调用才执行
    now_calls = 0;
    auto lambda_now = [] { log_value(now()); };
    d2x::check_eq(now_calls, 0, "lambda 定义时不调用 now()");

    lambda_now();
    d2x::check_eq(now_calls, 1, "lambda 调用时才执行 now()");

    // 5. bind 若要延迟, 必须再套一层 bind 或 std::ref, 复杂度立刻上升
    now_calls = 0;
    auto bound_lazy = std::bind(log_value, std::bind(now));
    bound_lazy();
    d2x::check_eq(now_calls, D2X_YOUR_ANSWER,
                  "嵌套 bind 之后, now() 是在调用 bound_lazy 时执行的吗?");

    d2x::wait(); // 路障: 读完本课删除这一行, 进入下一个练习

    return 0;
}
