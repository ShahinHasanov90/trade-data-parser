/**
 * @file common.h
 * @brief Shared types, error codes, and macros for the trade data parser.
 *
 * This header defines the foundational types and constants used across all
 * parser modules. Include this from every source file in the project.
 */

#ifndef TRADE_PARSER_COMMON_H
#define TRADE_PARSER_COMMON_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* ---------------------------------------------------------------------------
 * Version
 * ------------------------------------------------------------------------ */
#define TDP_VERSION_MAJOR 1
#define TDP_VERSION_MINOR 0
#define TDP_VERSION_PATCH 0
#define TDP_VERSION_STRING "1.0.0"

/* ---------------------------------------------------------------------------
 * Limits
 * ------------------------------------------------------------------------ */
#define TDP_MAX_FIELD_NAME    64
#define TDP_MAX_FIELD_VALUE   4096
#define TDP_MAX_FIELDS        128
#define TDP_MAX_LINE_LENGTH   65536
#define TDP_MAX_PATH          1024

/* ---------------------------------------------------------------------------
 * Error codes
 * ------------------------------------------------------------------------ */
typedef enum {
    TDP_OK = 0,                /**< Success */
    TDP_ERR_NULL_PTR,          /**< NULL pointer argument */
    TDP_ERR_ALLOC,             /**< Memory allocation failure */
    TDP_ERR_IO,                /**< I/O error (open, read, write) */
    TDP_ERR_MMAP,              /**< Memory-mapping failure */
    TDP_ERR_PARSE,             /**< Generic parse error */
    TDP_ERR_FORMAT,            /**< Invalid format specification */
    TDP_ERR_OVERFLOW,          /**< Buffer or numeric overflow */
    TDP_ERR_INVALID_FIELD,     /**< Invalid field definition */
    TDP_ERR_INVALID_VALUE,     /**< Value fails validation */
    TDP_ERR_CONFIG,            /**< Configuration file error */
    TDP_ERR_UNSUPPORTED,       /**< Unsupported operation or format */
    TDP_ERR_EOF,               /**< End of file / data */
    TDP_ERR_COUNT              /**< Sentinel – must be last */
} tdp_error_t;

/* ---------------------------------------------------------------------------
 * Field types
 * ------------------------------------------------------------------------ */
typedef enum {
    TDP_FIELD_STRING = 0,
    TDP_FIELD_INTEGER,
    TDP_FIELD_FLOAT,
    TDP_FIELD_DATE,
    TDP_FIELD_TYPE_COUNT
} tdp_field_type_t;

/* ---------------------------------------------------------------------------
 * Format identifiers
 * ------------------------------------------------------------------------ */
typedef enum {
    TDP_FORMAT_CSV = 0,
    TDP_FORMAT_FIXED,
    TDP_FORMAT_EDIFACT,
    TDP_FORMAT_JSON,
    TDP_FORMAT_BINARY,
    TDP_FORMAT_COUNT
} tdp_format_t;

/* ---------------------------------------------------------------------------
 * String view – non-owning reference into a buffer (zero-copy)
 * ------------------------------------------------------------------------ */
typedef struct {
    const char *data;   /**< Pointer to the start of the string (not NUL-terminated) */
    size_t      len;    /**< Number of bytes */
} tdp_strview_t;

/* ---------------------------------------------------------------------------
 * Field value – tagged union for parsed field data
 * ------------------------------------------------------------------------ */
typedef struct {
    tdp_field_type_t type;
    union {
        tdp_strview_t str_val;
        int64_t       int_val;
        double        flt_val;
        struct {
            int year;
            int month;
            int day;
        } date_val;
    } v;
} tdp_value_t;

/* ---------------------------------------------------------------------------
 * Field definition – describes one column / field
 * ------------------------------------------------------------------------ */
typedef struct {
    char             name[TDP_MAX_FIELD_NAME];
    tdp_field_type_t type;
    size_t           start;   /**< Start position (fixed-width only) */
    size_t           length;  /**< Field length   (fixed-width only) */
    bool             required;
} tdp_field_def_t;

/* ---------------------------------------------------------------------------
 * Record – a single parsed row / message
 * ------------------------------------------------------------------------ */
typedef struct {
    tdp_value_t  fields[TDP_MAX_FIELDS];
    size_t       field_count;
} tdp_record_t;

/* ---------------------------------------------------------------------------
 * Utility macros
 * ------------------------------------------------------------------------ */

/** Return an error string for a given error code. */
const char *tdp_error_str(tdp_error_t err);

/** Create a string view from a C string literal or NUL-terminated string. */
#define TDP_SV(cstr) ((tdp_strview_t){ .data = (cstr), .len = strlen((cstr)) })

/** Create a string view from pointer and length. */
#define TDP_SV_LEN(ptr, n) ((tdp_strview_t){ .data = (ptr), .len = (n) })

/** Convenience: check and propagate errors. */
#define TDP_TRY(expr) do {             \
    tdp_error_t _err = (expr);         \
    if (_err != TDP_OK) return _err;   \
} while (0)

#endif /* TRADE_PARSER_COMMON_H */
