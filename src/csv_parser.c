/**
 * @file csv_parser.c
 * @brief RFC 4180 compliant CSV parser implementation.
 */

#include "csv_parser.h"
#include "field.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------------------------------------------------------------------------
 * Internal state
 * ------------------------------------------------------------------------ */

typedef enum {
    CSV_STATE_FIELD_START,
    CSV_STATE_UNQUOTED,
    CSV_STATE_QUOTED,
    CSV_STATE_QUOTE_SEEN,
} csv_state_t;

struct csv_parser {
    csv_config_t  cfg;
    csv_state_t   state;
    size_t        row;
    size_t        col;
    char         *field_buf;      /* Buffer for current field */
    size_t        field_len;
    size_t        field_cap;
};

/* ---------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------ */

static tdp_error_t ensure_field_buf(csv_parser_t *p, size_t need)
{
    if (p->field_cap >= need) return TDP_OK;
    size_t new_cap = p->field_cap ? p->field_cap * 2 : 256;
    while (new_cap < need) new_cap *= 2;
    char *tmp = realloc(p->field_buf, new_cap);
    if (!tmp) return TDP_ERR_ALLOC;
    p->field_buf = tmp;
    p->field_cap = new_cap;
    return TDP_OK;
}

static tdp_error_t emit_field(csv_parser_t *p)
{
    tdp_strview_t sv;
    sv.data = p->field_buf;
    sv.len  = p->field_len;

    /* Trim spaces if requested */
    if (p->cfg.trim_spaces && sv.len > 0) {
        while (sv.len > 0 && isspace((unsigned char)sv.data[0])) {
            sv.data++;
            sv.len--;
        }
        while (sv.len > 0 && isspace((unsigned char)sv.data[sv.len - 1])) {
            sv.len--;
        }
    }

    if (p->cfg.on_field) {
        tdp_error_t err = p->cfg.on_field(sv, p->row, p->col, p->cfg.user_ctx);
        if (err != TDP_OK) return err;
    }

    p->col++;
    p->field_len = 0;
    return TDP_OK;
}

static tdp_error_t emit_row(csv_parser_t *p)
{
    if (p->cfg.on_row) {
        tdp_error_t err = p->cfg.on_row(p->row, p->col, p->cfg.user_ctx);
        if (err != TDP_OK) return err;
    }
    p->row++;
    p->col = 0;
    return TDP_OK;
}

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------ */

csv_config_t csv_config_default(void)
{
    csv_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.delimiter  = ',';
    cfg.quote_char = '"';
    cfg.has_header = false;
    cfg.trim_spaces = false;
    cfg.on_field   = NULL;
    cfg.on_row     = NULL;
    cfg.user_ctx   = NULL;
    return cfg;
}

tdp_error_t csv_parser_create(const csv_config_t *cfg, csv_parser_t **out)
{
    if (!cfg || !out) return TDP_ERR_NULL_PTR;

    csv_parser_t *p = calloc(1, sizeof(*p));
    if (!p) return TDP_ERR_ALLOC;

    p->cfg       = *cfg;
    p->state     = CSV_STATE_FIELD_START;
    p->row       = 0;
    p->col       = 0;
    p->field_buf = NULL;
    p->field_len = 0;
    p->field_cap = 0;

    TDP_TRY(ensure_field_buf(p, 256));

    *out = p;
    return TDP_OK;
}

tdp_error_t csv_parser_feed(csv_parser_t *parser, const char *data, size_t len)
{
    if (!parser || !data) return TDP_ERR_NULL_PTR;

    char delim = parser->cfg.delimiter;
    char quote = parser->cfg.quote_char;

    for (size_t i = 0; i < len; i++) {
        char c = data[i];

        switch (parser->state) {
        case CSV_STATE_FIELD_START:
            if (c == quote) {
                parser->state = CSV_STATE_QUOTED;
            } else if (c == delim) {
                TDP_TRY(emit_field(parser));
            } else if (c == '\n') {
                TDP_TRY(emit_field(parser));
                TDP_TRY(emit_row(parser));
            } else if (c == '\r') {
                /* Ignore CR; expect LF to follow */
            } else {
                TDP_TRY(ensure_field_buf(parser, parser->field_len + 1));
                parser->field_buf[parser->field_len++] = c;
                parser->state = CSV_STATE_UNQUOTED;
            }
            break;

        case CSV_STATE_UNQUOTED:
            if (c == delim) {
                TDP_TRY(emit_field(parser));
                parser->state = CSV_STATE_FIELD_START;
            } else if (c == '\n') {
                TDP_TRY(emit_field(parser));
                TDP_TRY(emit_row(parser));
                parser->state = CSV_STATE_FIELD_START;
            } else if (c == '\r') {
                /* Ignore CR */
            } else {
                TDP_TRY(ensure_field_buf(parser, parser->field_len + 1));
                parser->field_buf[parser->field_len++] = c;
            }
            break;

        case CSV_STATE_QUOTED:
            if (c == quote) {
                parser->state = CSV_STATE_QUOTE_SEEN;
            } else {
                TDP_TRY(ensure_field_buf(parser, parser->field_len + 1));
                parser->field_buf[parser->field_len++] = c;
            }
            break;

        case CSV_STATE_QUOTE_SEEN:
            if (c == quote) {
                /* Escaped quote inside quoted field */
                TDP_TRY(ensure_field_buf(parser, parser->field_len + 1));
                parser->field_buf[parser->field_len++] = quote;
                parser->state = CSV_STATE_QUOTED;
            } else if (c == delim) {
                TDP_TRY(emit_field(parser));
                parser->state = CSV_STATE_FIELD_START;
            } else if (c == '\n') {
                TDP_TRY(emit_field(parser));
                TDP_TRY(emit_row(parser));
                parser->state = CSV_STATE_FIELD_START;
            } else if (c == '\r') {
                /* Ignore CR */
                parser->state = CSV_STATE_QUOTE_SEEN;
            } else {
                /* Character after closing quote – append anyway */
                TDP_TRY(ensure_field_buf(parser, parser->field_len + 1));
                parser->field_buf[parser->field_len++] = c;
                parser->state = CSV_STATE_UNQUOTED;
            }
            break;
        }
    }

    return TDP_OK;
}

tdp_error_t csv_parser_finish(csv_parser_t *parser)
{
    if (!parser) return TDP_ERR_NULL_PTR;

    /* Flush the last field if there's pending data or we're mid-row */
    if (parser->field_len > 0 || parser->col > 0) {
        TDP_TRY(emit_field(parser));
        TDP_TRY(emit_row(parser));
    }

    parser->state = CSV_STATE_FIELD_START;
    return TDP_OK;
}

tdp_error_t csv_parse_buffer(const csv_config_t *cfg, const char *data, size_t len)
{
    csv_parser_t *parser = NULL;
    TDP_TRY(csv_parser_create(cfg, &parser));

    tdp_error_t err = csv_parser_feed(parser, data, len);
    if (err == TDP_OK) {
        err = csv_parser_finish(parser);
    }
    csv_parser_destroy(parser);
    return err;
}

/* ---------------------------------------------------------------------------
 * Record collection context
 * ------------------------------------------------------------------------ */

typedef struct {
    tdp_record_t *records;
    size_t        count;
    size_t        capacity;
    size_t        cur_col;
} collect_ctx_t;

static tdp_error_t collect_field_cb(tdp_strview_t field, size_t row,
                                    size_t col, void *ctx)
{
    collect_ctx_t *c = ctx;
    (void)row;

    /* Ensure we have capacity for this row */
    if (c->count == 0 || col == 0) {
        if (c->count >= c->capacity) {
            size_t new_cap = c->capacity ? c->capacity * 2 : 64;
            tdp_record_t *tmp = realloc(c->records, new_cap * sizeof(*tmp));
            if (!tmp) return TDP_ERR_ALLOC;
            c->records  = tmp;
            c->capacity = new_cap;
        }
        if (col == 0) {
            memset(&c->records[c->count], 0, sizeof(tdp_record_t));
        }
    }

    if (col < TDP_MAX_FIELDS) {
        tdp_record_t *rec = &c->records[c->count];
        rec->fields[col].type      = TDP_FIELD_STRING;
        rec->fields[col].v.str_val = field;
        if (col + 1 > rec->field_count) {
            rec->field_count = col + 1;
        }
    }
    c->cur_col = col;
    return TDP_OK;
}

static tdp_error_t collect_row_cb(size_t row, size_t cols, void *ctx)
{
    collect_ctx_t *c = ctx;
    (void)row;
    (void)cols;
    c->count++;
    return TDP_OK;
}

tdp_error_t csv_parse_records(const csv_config_t *cfg, const char *data,
                              size_t len, tdp_record_t **records,
                              size_t *record_count)
{
    if (!cfg || !data || !records || !record_count)
        return TDP_ERR_NULL_PTR;

    collect_ctx_t ctx = { NULL, 0, 0, 0 };

    csv_config_t local_cfg = *cfg;
    local_cfg.on_field  = collect_field_cb;
    local_cfg.on_row    = collect_row_cb;
    local_cfg.user_ctx  = &ctx;

    csv_parser_t *parser = NULL;
    tdp_error_t err = csv_parser_create(&local_cfg, &parser);
    if (err != TDP_OK) return err;

    err = csv_parser_feed(parser, data, len);
    if (err == TDP_OK) {
        err = csv_parser_finish(parser);
    }
    csv_parser_destroy(parser);

    if (err != TDP_OK) {
        free(ctx.records);
        *records      = NULL;
        *record_count = 0;
        return err;
    }

    *records      = ctx.records;
    *record_count = ctx.count;
    return TDP_OK;
}

tdp_field_type_t csv_infer_type(tdp_strview_t field)
{
    if (field.len == 0) return TDP_FIELD_STRING;

    /* Check for date: YYYY-MM-DD or YYYYMMDD */
    if (field.len == 10 && field.data[4] == '-' && field.data[7] == '-') {
        bool is_date = true;
        for (size_t i = 0; i < 10; i++) {
            if (i == 4 || i == 7) continue;
            if (!isdigit((unsigned char)field.data[i])) { is_date = false; break; }
        }
        if (is_date) return TDP_FIELD_DATE;
    }
    if (field.len == 8) {
        bool all_digits = true;
        for (size_t i = 0; i < 8; i++) {
            if (!isdigit((unsigned char)field.data[i])) { all_digits = false; break; }
        }
        /* Heuristic: 8-digit number starting with 19 or 20 is likely a date */
        if (all_digits && (field.data[0] == '1' || field.data[0] == '2')) {
            return TDP_FIELD_DATE;
        }
    }

    /* Check for integer */
    {
        bool is_int = true;
        size_t start = 0;
        if (field.data[0] == '-' || field.data[0] == '+') start = 1;
        if (start >= field.len) is_int = false;
        for (size_t i = start; i < field.len && is_int; i++) {
            if (!isdigit((unsigned char)field.data[i])) is_int = false;
        }
        if (is_int) return TDP_FIELD_INTEGER;
    }

    /* Check for float */
    {
        bool is_float = true;
        bool has_dot = false;
        size_t start = 0;
        if (field.data[0] == '-' || field.data[0] == '+') start = 1;
        if (start >= field.len) is_float = false;
        for (size_t i = start; i < field.len && is_float; i++) {
            if (field.data[i] == '.') {
                if (has_dot) is_float = false;
                has_dot = true;
            } else if (!isdigit((unsigned char)field.data[i])) {
                is_float = false;
            }
        }
        if (is_float && has_dot) return TDP_FIELD_FLOAT;
    }

    return TDP_FIELD_STRING;
}

void csv_parser_destroy(csv_parser_t *parser)
{
    if (!parser) return;
    free(parser->field_buf);
    free(parser);
}
