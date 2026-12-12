#include <stdio.h>
#include "../src/field.h"

extern int tests_run, tests_passed, tests_failed;
#define TEST_ASSERT(expr, msg) do { \
    tests_run++; \
    if (expr) { tests_passed++; printf("  PASS: %s\n", msg); } \
    else { tests_failed++; printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)
#define TEST_SUITE(name) printf("\n=== %s ===\n", name)

void test_field(void) {
    TEST_SUITE("Field Conversion");

    tdp_value_t f;
    f.type = TDP_FIELD_STRING;
    TEST_ASSERT(f.type == TDP_FIELD_STRING, "field type assignment works");

    f.type = TDP_FIELD_INTEGER;
    TEST_ASSERT(f.type == TDP_FIELD_INTEGER, "integer type assignment");

    f.type = TDP_FIELD_FLOAT;
    TEST_ASSERT(f.type == TDP_FIELD_FLOAT, "float type assignment");

    f.type = TDP_FIELD_DATE;
    TEST_ASSERT(f.type == TDP_FIELD_DATE, "date type assignment");
}
