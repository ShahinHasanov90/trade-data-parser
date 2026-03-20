/**
 * @file fixed_parser.c
 * @brief Fixed-width format parser implementation.
 */

#include "fixed_parser.h"
#include "field.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* ---------------------------------------------------------------------------
 * Configuration management
 * ------------------------------------------------------------------------ */

tdp_error_t fixed_config_load(const char *path, fixed_config_t *cfg)
{
    if (!path || !cfg) return TDP_ERR_NULL_PTR;

    FILE *fp = fopen(path, "r");
    if (!fp) return TDP_ERR_IO;

    memset(cfg, 0, sizeof(*cfg));
    cfg->trim_spaces = true;

    tdp_field_def_t defs[TDP_MAX_FIELDS];
    size_t count = 0;
    size_t max_end = 0;

    char line[512];
    while (fgets(line, sizeof(line), fp) && count < TDP_MAX_FIELDS) {
        /* Skip comments and blank lines */
        char *p = line;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p == '#' || *p == '\0' || *p == '\n') continue;

        char name[TDP_MAX_FIELD_NAME];
        unsigned start, length;
        char type_str[32];
        int n = sscanf(p, "%63s %u %u %31s", name, &start, &length, type_str);
        if (n < 3) continue;

        tdp_field_def_t *d = &defs[count];
        memset(d, 0, sizeof(*d));
        strncpy(d->name, name, TDP_MAX_FIELD_NAME - 1);
        d->start  = start;
        d->length = length;

        if (n >= 4) {
            if (strcmp(type_str, "int") == 0 || strcmp(type_str, "integer") == 0) {
                d->type = TDP_FIELD_INTEGER;
            } else if (strcmp(type_str, "float") == 0 || strcmp(type_str, "double") == 0) {
                d->type = TDP_FIELD_FLOAT;
            } else if (strcmp(type_str, "date") == 0) {
                d->type = TDP_FIELD_DATE;
            } else {
                d->type = TDP_FIELD_STRING;
            }
        } else {
            d->type = TDP_FIELD_STRING;
        }

        size_t end = d->start + d->length;
        if (end > max_end) max_end = end;
        count++;
    }

    fclose(fp);

    if (count == 0) return TDP_ERR_CONFIG;

    return fixed_config_create(defs, count, max_end, cfg);
}

tdp_error_t fixed_config_create(const tdp_field_def_t *defs, size_t count,
                                size_t record_len, fixed_config_t *cfg)
{
    if (!defs || !cfg) return TDP_ERR_NULL_PTR;
    if (count == 0)    return TDP_ERR_INVALID_FIELD;

    cfg->fields = malloc(count * sizeof(tdp_field_def_t));
    if (!cfg->fields) return TDP_ERR_ALLOC;

    memcpy(cfg->fields, defs, count * sizeof(tdp_field_def_t));
    cfg->field_count = count;
    cfg->trim_spaces = true;

    if (record_len == 0) {
        size_t max_end = 0;
        for (size_t i = 0; i < count; i++) {
            size_t end = defs[i].start + defs[i].length;
            if (end > max_end) max_end = end;
        }
        cfg->record_len = max_end;
    } else {
        cfg->record_len = record_len;
    }

    return TDP_OK;
}

void fixed_config_free(fixed_config_t *cfg)
{
    if (!cfg) return;
    free(cfg->fields);
    cfg->fields      = NULL;
    cfg->field_count  = 0;
    cfg->record_len   = 0;
}

/* ---------------------------------------------------------------------------
 * Parsing
 * ------------------------------------------------------------------------ */

tdp_error_t fixed_parse_line(const fixed_config_t *cfg,
                             const char *line, size_t len,
                             tdp_record_t *record)
{
    if (!cfg || !line || !record) return TDP_ERR_NULL_PTR;

    memset(record, 0, sizeof(*record));
    record->field_count = cfg->field_count;

    for (size_t i = 0; i < cfg->field_count && i < TDP_MAX_FIELDS; i++) {
        const tdp_field_def_t *def = &cfg->fields[i];
        tdp_value_t *val = &record->fields[i];

        if (def->start >= len) {
            /* Field starts beyond available data – set empty */
            val->type       = TDP_FIELD_STRING;
            val->v.str_val  = TDP_SV_LEN("", 0);
            continue;
        }

        const char *fdata = line + def->start;
        size_t flen = def->length;
        if (def->start + flen > len) {
            flen = len - def->start;
        }

        /* Trim trailing spaces */
        if (cfg->trim_spaces) {
            while (flen > 0 && isspace((unsigned char)fdata[flen - 1])) {
                flen--;
            }
        }

        tdp_strview_t sv = TDP_SV_LEN(fdata, flen);

        switch (def->type) {
        case TDP_FIELD_INTEGER: {
            int64_t ival;
            if (field_parse_int(sv, &ival) == TDP_OK) {
                *val = field_value_int(ival);
            } else {
                val->type      = TDP_FIELD_STRING;
                val->v.str_val = sv;
            }
            break;
        }
        case TDP_FIELD_FLOAT: {
            double fval;
            if (field_parse_float(sv, &fval) == TDP_OK) {
                *val = field_value_float(fval);
            } else {
                val->type      = TDP_FIELD_STRING;
                val->v.str_val = sv;
            }
            break;
        }
        case TDP_FIELD_DATE: {
            int y, m, d;
            if (field_parse_date(sv, &y, &m, &d) == TDP_OK) {
                *val = field_value_date(y, m, d);
            } else {
                val->type      = TDP_FIELD_STRING;
                val->v.str_val = sv;
            }
            break;
        }
        default:
            val->type      = TDP_FIELD_STRING;
            val->v.str_val = sv;
            break;
        }
    }

    return TDP_OK;
}

tdp_error_t fixed_parse_buffer(const fixed_config_t *cfg,
                               const char *data, size_t len,
                               fixed_record_cb cb, void *ctx,
                               tdp_record_t **records, size_t *record_count)
{
    if (!cfg || !data) return TDP_ERR_NULL_PTR;

    /* Count lines */
    size_t est_rows = 0;
    for (size_t i = 0; i < len; i++) {
        if (data[i] == '\n') est_rows++;
    }
    if (len > 0 && data[len - 1] != '\n') est_rows++;

    tdp_record_t *recs = NULL;
    size_t rcount = 0;

    if (records) {
        recs = malloc(est_rows * sizeof(tdp_record_t));
        if (!recs && est_rows > 0) return TDP_ERR_ALLOC;
    }

    const char *line_start = data;
    size_t row = 0;
    for (size_t i = 0; i <= len; i++) {
        bool is_eol = (i == len) || (data[i] == '\n');
        if (!is_eol) continue;

        size_t line_len = (data + i) - line_start;
        /* Strip trailing CR */
        if (line_len > 0 && line_start[line_len - 1] == '\r') {
            line_len--;
        }

        if (line_len == 0) {
            line_start = data + i + 1;
            continue;
        }

        tdp_record_t rec;
        TDP_TRY(fixed_parse_line(cfg, line_start, line_len, &rec));

        if (cb) {
            tdp_error_t err = cb(&rec, row, ctx);
            if (err != TDP_OK) {
                free(recs);
                return err;
            }
        }

        if (recs) {
            recs[rcount] = rec;
        }
        rcount++;
        row++;

        line_start = data + i + 1;
    }

    if (records)      *records      = recs;
    if (record_count) *record_count = rcount;
    return TDP_OK;
}
