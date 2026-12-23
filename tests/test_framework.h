#ifndef CC3K_TESTS_TEST_FRAMEWORK_H_
#define CC3K_TESTS_TEST_FRAMEWORK_H_

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace cc3k_test {

struct TestCase {
    std::string suite;
    std::string name;
    std::function<void()> fn;
};

struct TestFailure : public std::runtime_error {
    explicit TestFailure(const std::string &msg) : std::runtime_error(msg) {}
};

inline std::vector<TestCase> &registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char *suite, const char *name, std::function<void()> fn) {
        registry().push_back(TestCase{suite, name, std::move(fn)});
    }
};

template <typename T, typename std::enable_if<!std::is_enum<T>::value, int>::type = 0>
std::string toString(const T &value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

template <typename T, typename std::enable_if<std::is_enum<T>::value, int>::type = 0>
std::string toString(T value) {
    return std::to_string(static_cast<typename std::underlying_type<T>::type>(value));
}

inline std::string toString(bool value) {
    return value ? "true" : "false";
}

inline std::string toString(std::nullptr_t) {
    return "nullptr";
}

inline int runAllTests(const std::string &filter = "") {
    int passed = 0;
    int failed = 0;
    int skipped = 0;

    for (const auto &tc : registry()) {
        const std::string fullName = tc.suite + "." + tc.name;
        if (!filter.empty() && fullName.find(filter) == std::string::npos) {
            ++skipped;
            continue;
        }
        try {
            tc.fn();
            std::cout << "[  PASS  ] " << fullName << '\n';
            ++passed;
        } catch (const TestFailure &err) {
            std::cerr << "[  FAIL  ] " << fullName << '\n' << "           " << err.what() << '\n';
            ++failed;
        } catch (const std::exception &err) {
            std::cerr << "[  FAIL  ] " << fullName << '\n'
                      << "           Unexpected exception: " << err.what() << '\n';
            ++failed;
        } catch (...) {
            std::cerr << "[  FAIL  ] " << fullName << '\n'
                      << "           Unexpected non-std exception\n";
            ++failed;
        }
    }

    std::cout << "\nSummary: " << passed << " passed, " << failed << " failed";
    if (skipped > 0) {
        std::cout << ", " << skipped << " skipped";
    }
    std::cout << '\n';
    return failed == 0 ? 0 : 1;
}

} // namespace cc3k_test

#define TEST(Suite, Name)                                                                          \
    static void cc3k_test_fn_##Suite##_##Name();                                                   \
    static ::cc3k_test::Registrar cc3k_test_reg_##Suite##_##Name(#Suite, #Name,                    \
                                                                 cc3k_test_fn_##Suite##_##Name);   \
    static void cc3k_test_fn_##Suite##_##Name()

#define EXPECT_TRUE(cond)                                                                          \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": expected true: " << #cond;                   \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#define EXPECT_FALSE(cond)                                                                         \
    do {                                                                                           \
        if (cond) {                                                                                \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": expected false: " << #cond;                  \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#define EXPECT_EQ(actual, expected)                                                                \
    do {                                                                                           \
        const auto &_a = (actual);                                                                 \
        const auto &_e = (expected);                                                               \
        if (!(_a == _e)) {                                                                         \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": expected " << #actual << " == " << #expected \
                 << " (got " << ::cc3k_test::toString(_a) << ", expected "                         \
                 << ::cc3k_test::toString(_e) << ")";                                              \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#define EXPECT_NE(actual, unexpected)                                                              \
    do {                                                                                           \
        const auto &_a = (actual);                                                                 \
        const auto &_u = (unexpected);                                                             \
        if (_a == _u) {                                                                            \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": expected " << #actual                        \
                 << " != " << #unexpected << " (both were " << ::cc3k_test::toString(_a) << ")";   \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#define EXPECT_NEAR(actual, expected, tol)                                                         \
    do {                                                                                           \
        const double _a = static_cast<double>(actual);                                             \
        const double _e = static_cast<double>(expected);                                           \
        if (std::fabs(_a - _e) > static_cast<double>(tol)) {                                       \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": expected " << #actual << " ~= " << #expected \
                 << " (got " << _a << ", expected " << _e << ")";                                  \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#define EXPECT_CONTAINS(haystack, needle)                                                          \
    do {                                                                                           \
        const std::string _h = (haystack);                                                         \
        const std::string _n = (needle);                                                           \
        if (_h.find(_n) == std::string::npos) {                                                    \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": expected substring \"" << _n                 \
                 << "\" not found";                                                                \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#define EXPECT_NOT_CONTAINS(haystack, needle)                                                      \
    do {                                                                                           \
        const std::string _h = (haystack);                                                         \
        const std::string _n = (needle);                                                           \
        if (_h.find(_n) != std::string::npos) {                                                    \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": unexpected substring \"" << _n               \
                 << "\" was found";                                                                \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#define EXPECT_THROWS(expr, ExceptionType)                                                         \
    do {                                                                                           \
        bool _threw = false;                                                                       \
        try {                                                                                      \
            (void)(expr);                                                                          \
        } catch (const ExceptionType &) {                                                          \
            _threw = true;                                                                         \
        }                                                                                          \
        if (!_threw) {                                                                             \
            std::ostringstream _oss;                                                               \
            _oss << __FILE__ << ":" << __LINE__ << ": expected " << #ExceptionType                 \
                 << " from: " << #expr;                                                            \
            throw ::cc3k_test::TestFailure(_oss.str());                                            \
        }                                                                                          \
    } while (false)

#endif
