#ifndef LEARNSMART_TEST_FRAMEWORK_H
#define LEARNSMART_TEST_FRAMEWORK_H

#include <iostream>
#include <string>
#include <vector>

inline int& passCount() { static int n = 0; return n; }
inline int& failCount() { static int n = 0; return n; }

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) {                                                              \
            ++passCount();                                                       \
        } else {                                                                 \
            ++failCount();                                                       \
            std::cerr << __FILE__ << ":" << __LINE__ << " CHECK failed: " #cond "\n"; \
        }                                                                        \
    } while (0)

#define CHECK_EQ(actual, expected)                                               \
    do {                                                                         \
        auto actual_value = (actual);                                            \
        auto expected_value = (expected);                                        \
        if (actual_value == expected_value) {                                    \
            ++passCount();                                                       \
        } else {                                                                 \
            ++failCount();                                                       \
            std::cerr << __FILE__ << ":" << __LINE__ << " CHECK_EQ failed: " #actual \
                      << " was " << actual_value << ", expected " << expected_value << "\n"; \
        }                                                                        \
    } while (0)

inline std::string joinIds(const std::vector<std::string>& items) {
    std::string out;
    for (size_t i = 0; i < items.size(); ++i) {
        if (i) out += ",";
        out += items[i];
    }
    return out;
}

inline int finishTests(const std::string& suite) {
    std::cout << suite << ": " << passCount() << " passed, " << failCount() << " failed\n";
    return failCount() == 0 ? 0 : 1;
}

#endif
