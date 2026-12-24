#pragma once

#include <iostream>
#include <vector>

namespace test {

struct Case {
    const char* name;
    void (*run)();
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failures() {
    static int count = 0;
    return count;
}

struct Register {
    Register(const char* name, void (*run)()) { registry().push_back({name, run}); }
};

inline void fail(const char* file, int line, const char* expression) {
    ++failures();
    std::cout << "  " << file << ':' << line << ": CHECK failed: " << expression << '\n';
}

inline int run_all() {
    int failed_cases = 0;
    for (const auto& c : registry()) {
        const int before = failures();
        c.run();
        const bool passed = failures() == before;
        failed_cases += passed ? 0 : 1;
        std::cout << (passed ? "[PASS] " : "[FAIL] ") << c.name << '\n';
    }
    std::cout << registry().size() << " tests, " << failed_cases << " failed\n";
    return failed_cases == 0 ? 0 : 1;
}

}  // namespace test

#define TEST_CASE(name)                                        \
    static void name();                                        \
    static const test::Register register_##name(#name, &name); \
    static void name()

#define CHECK(expression)                                \
    do {                                                 \
        if (!(expression)) {                             \
            test::fail(__FILE__, __LINE__, #expression); \
        }                                                \
    } while (false)

// Leaves the current test when the rest of it depends on the condition.
#define REQUIRE(expression)                              \
    do {                                                 \
        if (!(expression)) {                             \
            test::fail(__FILE__, __LINE__, #expression); \
            return;                                      \
        }                                                \
    } while (false)
