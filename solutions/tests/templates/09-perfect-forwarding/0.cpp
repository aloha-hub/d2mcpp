// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/09-perfect-forwarding/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Job {
    std::string name;
    std::unique_ptr<int> payload;
    Job(const std::string& n, std::unique_ptr<int> p)
        : name(n), payload(std::move(p)) {}
};

template<class Product, class... Args>
Product build(Args&&... args) {
    return Product(std::forward<Args>(args)...);
}

bool run_case() {
    std::string label = "batch";
    auto p = std::make_unique<int>(7);
    auto job = build<Job>(label, std::move(p));
    if (!job.payload) return false;
    auto link = build<std::pair<int&, int>>(*job.payload, 3);
    link.first += link.second;
    return label == "batch" && job.name == label && !p
        && *job.payload == 10 && &link.first == job.payload.get();
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
