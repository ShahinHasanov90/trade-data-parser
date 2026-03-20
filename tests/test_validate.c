#include <stdio.h>
#include "../src/validate.h"

extern int tests_run, tests_passed, tests_failed;
#define TEST_ASSERT(expr, msg) do { \
    tests_run++; \
    if (expr) { tests_passed++; printf("  PASS: %s\n", msg); } \
    else { tests_failed++; printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)
#define TEST_SUITE(name) printf("\n=== %s ===\n", name)

void test_validate(void) {
    TEST_SUITE("Validation");

    TEST_ASSERT(validate_hs_code("847130") == true, "valid 6-digit HS code");
    TEST_ASSERT(validate_hs_code("8471301000") == true, "valid 10-digit HS code");
    TEST_ASSERT(validate_hs_code("123") == false, "reject short HS code");
    TEST_ASSERT(validate_hs_code("abcdef") == false, "reject non-numeric HS code");
    TEST_ASSERT(validate_hs_code(NULL) == false, "reject NULL HS code");

    TEST_ASSERT(validate_country_code("AZ") == true, "valid 2-char country");
    TEST_ASSERT(validate_country_code("USA") == true, "valid 3-char country");
    TEST_ASSERT(validate_country_code("az") == false, "reject lowercase country");
    TEST_ASSERT(validate_country_code("ABCD") == false, "reject 4-char country");

    TEST_ASSERT(validate_currency_code("USD") == true, "valid currency");
    TEST_ASSERT(validate_currency_code("AZN") == true, "valid AZN currency");
    TEST_ASSERT(validate_currency_code("US") == false, "reject short currency");

    TEST_ASSERT(validate_declaration_id("DCL-2024-001") == true, "valid declaration ID");
    TEST_ASSERT(validate_declaration_id("AB") == false, "reject short declaration ID");

    TEST_ASSERT(validate_positive_number("123.45") == true, "valid positive number");
    TEST_ASSERT(validate_positive_number("-5") == false, "reject negative number");
}
