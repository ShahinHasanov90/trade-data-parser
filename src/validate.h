/**
 * @file validate.h
 * @brief Field validation for trade data: HS codes, country codes,
 *        currency codes, declaration IDs and amounts.
 *
 * Declarations match the implementation in validate.c and the tests in
 * tests/test_validate.c (NUL-terminated C strings).
 */

#ifndef TRADE_PARSER_VALIDATE_H
#define TRADE_PARSER_VALIDATE_H

#include "../include/common.h"

/* ---------------------------------------------------------------------------
 * Types
 * ------------------------------------------------------------------------ */

/** Semantic kind of a field, used by validate_field(). */
typedef enum {
    FIELD_GENERIC = 0,
    FIELD_HS_CODE,
    FIELD_COUNTRY,
    FIELD_CURRENCY,
    FIELD_AMOUNT
} field_type_t;

/** Result of validate_field(). error_msg is a static string or NULL. */
typedef struct {
    bool        is_valid;
    const char *error_msg;
} validation_result_t;

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/** HS code: 6 to 10 ASCII digits. */
bool validate_hs_code(const char *code);

/** Country code: 2 or 3 upper-case letters (ISO 3166-1 alpha-2/alpha-3 shape). */
bool validate_country_code(const char *code);

/** Currency code: 3 upper-case letters (ISO 4217 shape). */
bool validate_currency_code(const char *code);

/** Declaration ID: 5 to 30 characters. */
bool validate_declaration_id(const char *id);

/** Non-negative decimal number with no trailing characters. */
bool validate_positive_number(const char *str);

/** Validate a value according to its semantic field kind. */
validation_result_t validate_field(const char *value, field_type_t type);

#endif /* TRADE_PARSER_VALIDATE_H */
