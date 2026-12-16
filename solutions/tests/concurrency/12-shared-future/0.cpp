// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/12-shared-future/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

bool run_case() {
    std::promise<int> source;
    auto once = source.get_future();
    auto shared = once.share();
    auto read = [shared] { return shared.get() + 1; };
    auto worker = std::async(std::launch::async, read);
    source.set_value(20);
    int first = shared.get();
    int second = shared.get();
    return !once.valid() && shared.valid() && first == 20
        && second == 20 && worker.get() == 21;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
