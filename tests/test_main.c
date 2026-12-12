/**
 * Test runner and assertion framework for trade-data-parser.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Shared with the other test_*.c files via `extern`. */
int tests_run = 0;
int tests_passed = 0;
int tests_failed = 0;

#define TEST_ASSERT(expr, msg) do { \
    tests_run++; \
    if (expr) { tests_passed++; printf("  PASS: %s\n", msg); } \
    else { tests_failed++; printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

#define TEST_SUITE(name) printf("\n=== %s ===\n", name)

/* Forward declarations */
void test_csv(void);
void test_fixed(void);
void test_field(void);
void test_validate(void);

int main(void) {
    printf("Trade Data Parser - Test Suite\n");
    printf("==============================\n");

    test_csv();
    test_field();
    test_validate();

    printf("\n==============================\n");
    printf("Results: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
