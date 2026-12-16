// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/09-perfect-forwarding/0.cpp
// Exercise/练习: templates | 09-perfect-forwarding | Perfect Forwarding in a Factory
// Tips/提示: Accept a forwarding reference pack and restore each argument's category during construction.
// Docs/文档: https://en.cppreference.com/w/cpp/utility/forward
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/09-perfect-forwarding.md
// Auto-Checker/自动检测命令: d2x checker templates-09-perfect-forwarding-0

// 1. Accept a forwarding reference pack and restore each argument's category during construction.
import std;
import d2x;

struct Job {
    std::string name;
    std::unique_ptr<int> payload;
    Job(const std::string& n, std::unique_ptr<int> p)
        : name(n), payload(std::move(p)) {}
};

template<class Product, class... Args>
Product build(D2X_YOUR_ANSWER) {
    return Product(D2X_YOUR_ANSWER);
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
