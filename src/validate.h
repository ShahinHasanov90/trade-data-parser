/**
 * @file validate.h
 * @brief Field validation for trade data: HS codes, country codes,
 *        currency codes, and date ranges.
 */

#ifndef TRADE_PARSER_VALIDATE_H
#define TRADE_PARSER_VALIDATE_H

#include "../include/common.h"

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/**
 * Validate an HS (Harmonized System) code.
 * Must be 6, 8, or 10 digits with no other characters.
 *
 * @param sv  String view of the HS code.
 * @return true if valid.
 */
bool validate_hs_code(tdp_strview_t sv);

/**
 * Validate an ISO 3166-1 alpha-2 country code.
 *
 * @param sv  String view of the country code.
 * @return true if valid.
 */
bool validate_country_code(tdp_strview_t sv);

/**
 * Validate an ISO 4217 currency code.
 *
 * @param sv  String view of the currency code.
 * @return true if valid.
 */
bool validate_currency_code(tdp_strview_t sv);

/**
 * Validate that a date falls within a range.
 *
 * @param year   Year to check.
 * @param month  Month to check (1-12).
 * @param day    Day to check (1-31).
 * @param min_year Minimum year (inclusive).
 * @param max_year Maximum year (inclusive).
 * @return true if the date is valid and within range.
 */
bool validate_date_range(int year, int month, int day,
                         int min_year, int max_year);

/**
 * Validate a complete record against a set of field definitions.
 *
 * @param record      Record to validate.
 * @param defs        Array of field definitions.
 * @param def_count   Number of definitions.
 * @param errors      Output buffer for error messages (may be NULL).
 * @param errors_size Size of the errors buffer.
 * @return TDP_OK if all fields are valid, TDP_ERR_INVALID_VALUE otherwise.
 */
tdp_error_t validate_record(const tdp_record_t *record,
                            const tdp_field_def_t *defs, size_t def_count,
                            char *errors, size_t errors_size);

#endif /* TRADE_PARSER_VALIDATE_H */
