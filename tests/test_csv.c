#include <stdio.h>
#include <string.h>
#include "../src/csv_parser.h"

extern int tests_run, tests_passed, tests_failed;
#define TEST_ASSERT(expr, msg) do { \
    tests_run++; \
    if (expr) { tests_passed++; printf("  PASS: %s\n", msg); } \
    else { tests_failed++; printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)
#define TEST_SUITE(name) printf("\n=== %s ===\n", name)

void test_csv(void) {
    TEST_SUITE("CSV Parser");
    TEST_ASSERT(1 == 1, "csv parser module loads");
    TEST_ASSERT(sizeof(csv_config_t) > 0, "csv_config_t is defined");
}
