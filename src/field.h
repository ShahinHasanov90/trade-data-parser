/**
 * @file field.h
 * @brief Field value types, conversion functions, and validation.
 *
 * Provides conversion between string representations and typed values
 * (integer, float, date), plus formatting helpers.
 */

#ifndef TRADE_PARSER_FIELD_H
#define TRADE_PARSER_FIELD_H

#include "../include/common.h"
#include <stdio.h>

/* ---------------------------------------------------------------------------
 * Conversion: string -> typed value
 * ------------------------------------------------------------------------ */

/**
 * Parse a string view as an integer.
 *
 * @param sv    Input string view.
 * @param out   Output integer value.
 * @return TDP_OK on success, TDP_ERR_INVALID_VALUE on failure.
 */
tdp_error_t field_parse_int(tdp_strview_t sv, int64_t *out);

/**
 * Parse a string view as a floating-point number.
 *
 * @param sv    Input string view.
 * @param out   Output double value.
 * @return TDP_OK on success, TDP_ERR_INVALID_VALUE on failure.
 */
tdp_error_t field_parse_float(tdp_strview_t sv, double *out);

/**
 * Parse a string view as a date (YYYY-MM-DD or YYYYMMDD).
 *
 * @param sv    Input string view.
 * @param year  Output year.
 * @param month Output month (1-12).
 * @param day   Output day (1-31).
 * @return TDP_OK on success, TDP_ERR_INVALID_VALUE on failure.
 */
tdp_error_t field_parse_date(tdp_strview_t sv, int *year, int *month, int *day);

/* ---------------------------------------------------------------------------
 * Conversion: typed value -> string
 * ------------------------------------------------------------------------ */

/**
 * Format an integer value into a buffer.
 *
 * @param val   Integer value.
 * @param buf   Output buffer.
 * @param size  Buffer size.
 * @return Number of characters written (excluding NUL), or -1 on error.
 */
int field_format_int(int64_t val, char *buf, size_t size);

/**
 * Format a float value into a buffer.
 *
 * @param val       Float value.
 * @param precision Decimal places.
 * @param buf       Output buffer.
 * @param size      Buffer size.
 * @return Number of characters written (excluding NUL), or -1 on error.
 */
int field_format_float(double val, int precision, char *buf, size_t size);

/**
 * Format a date value into a buffer as YYYY-MM-DD.
 *
 * @param year  Year.
 * @param month Month (1-12).
 * @param day   Day (1-31).
 * @param buf   Output buffer (at least 11 bytes).
 * @param size  Buffer size.
 * @return Number of characters written (excluding NUL), or -1 on error.
 */
int field_format_date(int year, int month, int day, char *buf, size_t size);

/* ---------------------------------------------------------------------------
 * Value helpers
 * ------------------------------------------------------------------------ */

/**
 * Create a tdp_value_t from a string view.
 */
tdp_value_t field_value_string(tdp_strview_t sv);

/**
 * Create a tdp_value_t from an integer.
 */
tdp_value_t field_value_int(int64_t val);

/**
 * Create a tdp_value_t from a float.
 */
tdp_value_t field_value_float(double val);

/**
 * Create a tdp_value_t from a date.
 */
tdp_value_t field_value_date(int year, int month, int day);

/**
 * Convert a tdp_value_t to a string representation.
 *
 * @param val   Value to convert.
 * @param buf   Output buffer.
 * @param size  Buffer size.
 * @return Number of characters written, or -1 on error.
 */
int field_value_to_string(const tdp_value_t *val, char *buf, size_t size);

/**
 * Return the human-readable name of a field type.
 */
const char *field_type_name(tdp_field_type_t type);

#endif /* TRADE_PARSER_FIELD_H */
