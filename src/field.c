/**
 * @file field.c
 * @brief Field value types, conversion functions, and formatting.
 */

#include "field.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <inttypes.h>

/* ---------------------------------------------------------------------------
 * Error strings
 * ------------------------------------------------------------------------ */

static const char *error_strings[] = {
    [TDP_OK]               = "success",
    [TDP_ERR_NULL_PTR]     = "null pointer",
    [TDP_ERR_ALLOC]        = "memory allocation failed",
    [TDP_ERR_IO]           = "I/O error",
    [TDP_ERR_MMAP]         = "memory mapping failed",
    [TDP_ERR_PARSE]        = "parse error",
    [TDP_ERR_FORMAT]       = "invalid format",
    [TDP_ERR_OVERFLOW]     = "overflow",
    [TDP_ERR_INVALID_FIELD] = "invalid field definition",
    [TDP_ERR_INVALID_VALUE] = "invalid value",
    [TDP_ERR_CONFIG]       = "configuration error",
    [TDP_ERR_UNSUPPORTED]  = "unsupported operation",
    [TDP_ERR_EOF]          = "end of file",
};

const char *tdp_error_str(tdp_error_t err)
{
    if (err < 0 || err >= TDP_ERR_COUNT) return "unknown error";
    return error_strings[err];
}

/* ---------------------------------------------------------------------------
 * String -> typed value
 * ------------------------------------------------------------------------ */

tdp_error_t field_parse_int(tdp_strview_t sv, int64_t *out)
{
    if (!out) return TDP_ERR_NULL_PTR;
    if (sv.len == 0 || !sv.data) return TDP_ERR_INVALID_VALUE;

    /* Copy to NUL-terminated buffer for strtoll */
    char buf[64];
    size_t copy_len = sv.len < sizeof(buf) - 1 ? sv.len : sizeof(buf) - 1;
    memcpy(buf, sv.data, copy_len);
    buf[copy_len] = '\0';

    /* Skip leading spaces */
    char *start = buf;
    while (*start && isspace((unsigned char)*start)) start++;
    if (*start == '\0') return TDP_ERR_INVALID_VALUE;

    char *end;
    errno = 0;
    long long val = strtoll(start, &end, 10);

    /* Skip trailing spaces */
    while (*end && isspace((unsigned char)*end)) end++;

    if (errno == ERANGE) return TDP_ERR_OVERFLOW;
    if (*end != '\0')    return TDP_ERR_INVALID_VALUE;

    *out = (int64_t)val;
    return TDP_OK;
}

tdp_error_t field_parse_float(tdp_strview_t sv, double *out)
{
    if (!out) return TDP_ERR_NULL_PTR;
    if (sv.len == 0 || !sv.data) return TDP_ERR_INVALID_VALUE;

    char buf[128];
    size_t copy_len = sv.len < sizeof(buf) - 1 ? sv.len : sizeof(buf) - 1;
    memcpy(buf, sv.data, copy_len);
    buf[copy_len] = '\0';

    char *start = buf;
    while (*start && isspace((unsigned char)*start)) start++;
    if (*start == '\0') return TDP_ERR_INVALID_VALUE;

    char *end;
    errno = 0;
    double val = strtod(start, &end);

    while (*end && isspace((unsigned char)*end)) end++;

    if (errno == ERANGE) return TDP_ERR_OVERFLOW;
    if (*end != '\0')    return TDP_ERR_INVALID_VALUE;

    *out = val;
    return TDP_OK;
}

tdp_error_t field_parse_date(tdp_strview_t sv, int *year, int *month, int *day)
{
    if (!year || !month || !day) return TDP_ERR_NULL_PTR;
    if (!sv.data) return TDP_ERR_INVALID_VALUE;

    /* Trim whitespace */
    while (sv.len > 0 && isspace((unsigned char)sv.data[0])) {
        sv.data++;
        sv.len--;
    }
    while (sv.len > 0 && isspace((unsigned char)sv.data[sv.len - 1])) {
        sv.len--;
    }

    int y = 0, m = 0, d = 0;

    if (sv.len == 10 && sv.data[4] == '-' && sv.data[7] == '-') {
        /* YYYY-MM-DD */
        for (int i = 0; i < 4; i++) {
            if (!isdigit((unsigned char)sv.data[i])) return TDP_ERR_INVALID_VALUE;
            y = y * 10 + (sv.data[i] - '0');
        }
        for (int i = 5; i < 7; i++) {
            if (!isdigit((unsigned char)sv.data[i])) return TDP_ERR_INVALID_VALUE;
            m = m * 10 + (sv.data[i] - '0');
        }
        for (int i = 8; i < 10; i++) {
            if (!isdigit((unsigned char)sv.data[i])) return TDP_ERR_INVALID_VALUE;
            d = d * 10 + (sv.data[i] - '0');
        }
    } else if (sv.len == 8) {
        /* YYYYMMDD */
        for (size_t i = 0; i < 8; i++) {
            if (!isdigit((unsigned char)sv.data[i])) return TDP_ERR_INVALID_VALUE;
        }
        y = (sv.data[0] - '0') * 1000 + (sv.data[1] - '0') * 100 +
            (sv.data[2] - '0') * 10   + (sv.data[3] - '0');
        m = (sv.data[4] - '0') * 10   + (sv.data[5] - '0');
        d = (sv.data[6] - '0') * 10   + (sv.data[7] - '0');
    } else {
        return TDP_ERR_INVALID_VALUE;
    }

    /* Basic validation */
    if (m < 1 || m > 12 || d < 1 || d > 31) return TDP_ERR_INVALID_VALUE;
    if (y < 1) return TDP_ERR_INVALID_VALUE;

    /* Days per month (non-leap) */
    static const int days_in_month[] = {
        0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int max_day = days_in_month[m];
    if (m == 2) {
        bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
        if (leap) max_day = 29;
    }
    if (d > max_day) return TDP_ERR_INVALID_VALUE;

    *year  = y;
    *month = m;
    *day   = d;
    return TDP_OK;
}

/* ---------------------------------------------------------------------------
 * Typed value -> string
 * ------------------------------------------------------------------------ */

int field_format_int(int64_t val, char *buf, size_t size)
{
    if (!buf || size == 0) return -1;
    return snprintf(buf, size, "%" PRId64, val);
}

int field_format_float(double val, int precision, char *buf, size_t size)
{
    if (!buf || size == 0) return -1;
    return snprintf(buf, size, "%.*f", precision, val);
}

int field_format_date(int year, int month, int day, char *buf, size_t size)
{
    if (!buf || size < 11) return -1;
    return snprintf(buf, size, "%04d-%02d-%02d", year, month, day);
}

/* ---------------------------------------------------------------------------
 * Value constructors
 * ------------------------------------------------------------------------ */

tdp_value_t field_value_string(tdp_strview_t sv)
{
    tdp_value_t v;
    v.type      = TDP_FIELD_STRING;
    v.v.str_val = sv;
    return v;
}

tdp_value_t field_value_int(int64_t val)
{
    tdp_value_t v;
    v.type      = TDP_FIELD_INTEGER;
    v.v.int_val = val;
    return v;
}

tdp_value_t field_value_float(double val)
{
    tdp_value_t v;
    v.type      = TDP_FIELD_FLOAT;
    v.v.flt_val = val;
    return v;
}

tdp_value_t field_value_date(int year, int month, int day)
{
    tdp_value_t v;
    v.type            = TDP_FIELD_DATE;
    v.v.date_val.year  = year;
    v.v.date_val.month = month;
    v.v.date_val.day   = day;
    return v;
}

int field_value_to_string(const tdp_value_t *val, char *buf, size_t size)
{
    if (!val || !buf || size == 0) return -1;

    switch (val->type) {
    case TDP_FIELD_STRING:
        if (val->v.str_val.data && val->v.str_val.len > 0) {
            size_t n = val->v.str_val.len < size - 1 ? val->v.str_val.len : size - 1;
            memcpy(buf, val->v.str_val.data, n);
            buf[n] = '\0';
            return (int)n;
        }
        buf[0] = '\0';
        return 0;

    case TDP_FIELD_INTEGER:
        return field_format_int(val->v.int_val, buf, size);

    case TDP_FIELD_FLOAT:
        return field_format_float(val->v.flt_val, 2, buf, size);

    case TDP_FIELD_DATE:
        return field_format_date(val->v.date_val.year, val->v.date_val.month,
                                 val->v.date_val.day, buf, size);

    default:
        buf[0] = '\0';
        return 0;
    }
}

const char *field_type_name(tdp_field_type_t type)
{
    switch (type) {
    case TDP_FIELD_STRING:  return "string";
    case TDP_FIELD_INTEGER: return "integer";
    case TDP_FIELD_FLOAT:   return "float";
    case TDP_FIELD_DATE:    return "date";
    default:                return "unknown";
    }
}
