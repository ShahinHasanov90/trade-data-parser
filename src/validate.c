/**
 * Field validation for customs trade data.
 * HS codes, ISO country/currency codes, date ranges.
 */

#include "validate.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

bool validate_hs_code(const char *code) {
    if (!code) return false;
    size_t len = strlen(code);
    if (len < 6 || len > 10) return false;
    for (size_t i = 0; i < len; i++) {
        if (!isdigit((unsigned char)code[i])) return false;
    }
    return true;
}

bool validate_country_code(const char *code) {
    if (!code) return false;
    size_t len = strlen(code);
    if (len != 2 && len != 3) return false;
    for (size_t i = 0; i < len; i++) {
        if (!isupper((unsigned char)code[i])) return false;
    }
    return true;
}

bool validate_currency_code(const char *code) {
    if (!code) return false;
    if (strlen(code) != 3) return false;
    for (int i = 0; i < 3; i++) {
        if (!isupper((unsigned char)code[i])) return false;
    }
    return true;
}

bool validate_declaration_id(const char *id) {
    if (!id) return false;
    size_t len = strlen(id);
    return (len >= 5 && len <= 30);
}

bool validate_positive_number(const char *str) {
    if (!str || *str == '\0') return false;
    char *end;
    double val = strtod(str, &end);
    return (*end == '\0' && val >= 0.0);
}

validation_result_t validate_field(const char *value, field_type_t type) {
    validation_result_t result = {.is_valid = false, .error_msg = NULL};

    switch (type) {
        case FIELD_HS_CODE:
            result.is_valid = validate_hs_code(value);
            if (!result.is_valid) result.error_msg = "Invalid HS code format";
            break;
        case FIELD_COUNTRY:
            result.is_valid = validate_country_code(value);
            if (!result.is_valid) result.error_msg = "Invalid country code";
            break;
        case FIELD_CURRENCY:
            result.is_valid = validate_currency_code(value);
            if (!result.is_valid) result.error_msg = "Invalid currency code";
            break;
        case FIELD_AMOUNT:
            result.is_valid = validate_positive_number(value);
            if (!result.is_valid) result.error_msg = "Invalid amount";
            break;
        default:
            result.is_valid = (value != NULL && strlen(value) > 0);
            break;
    }
    return result;
}
