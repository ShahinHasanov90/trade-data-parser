/**
 * @file writer.c
 * @brief Output writer implementation for CSV, JSON, and binary formats.
 */

#include "writer.h"
#include "field.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * Internal state
 * ------------------------------------------------------------------------ */

struct writer {
    writer_config_t cfg;
    FILE           *fp;
    size_t          rows_written;
    bool            begun;
};

/* ---------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------ */

/**
 * Write a CSV-escaped field value to the output stream.
 */
static tdp_error_t write_csv_field(FILE *fp, const char *data, size_t len,
                                   char delim)
{
    bool needs_quote = false;
    for (size_t i = 0; i < len; i++) {
        if (data[i] == delim || data[i] == '"' || data[i] == '\n' ||
            data[i] == '\r') {
            needs_quote = true;
            break;
        }
    }

    if (needs_quote) {
        fputc('"', fp);
        for (size_t i = 0; i < len; i++) {
            if (data[i] == '"') fputc('"', fp);
            fputc(data[i], fp);
        }
        fputc('"', fp);
    } else {
        fwrite(data, 1, len, fp);
    }

    return TDP_OK;
}

/**
 * Write a JSON-escaped string to the output stream.
 */
static void write_json_string(FILE *fp, const char *data, size_t len)
{
    fputc('"', fp);
    for (size_t i = 0; i < len; i++) {
        switch (data[i]) {
        case '"':  fputs("\\\"", fp); break;
        case '\\': fputs("\\\\", fp); break;
        case '\n': fputs("\\n", fp);  break;
        case '\r': fputs("\\r", fp);  break;
        case '\t': fputs("\\t", fp);  break;
        default:
            if ((unsigned char)data[i] < 0x20) {
                fprintf(fp, "\\u%04x", (unsigned char)data[i]);
            } else {
                fputc(data[i], fp);
            }
        }
    }
    fputc('"', fp);
}

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------ */

writer_config_t writer_config_default(void)
{
    writer_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.format      = TDP_FORMAT_CSV;
    cfg.delimiter   = ',';
    cfg.pretty_json = true;
    cfg.field_count = 0;
    return cfg;
}

tdp_error_t writer_create(const writer_config_t *cfg, FILE *fp, writer_t **out)
{
    if (!cfg || !fp || !out) return TDP_ERR_NULL_PTR;

    writer_t *w = calloc(1, sizeof(*w));
    if (!w) return TDP_ERR_ALLOC;

    w->cfg          = *cfg;
    w->fp           = fp;
    w->rows_written = 0;
    w->begun        = false;

    *out = w;
    return TDP_OK;
}

tdp_error_t writer_begin(writer_t *w)
{
    if (!w) return TDP_ERR_NULL_PTR;

    w->begun = true;

    switch (w->cfg.format) {
    case TDP_FORMAT_CSV:
        /* Write header row if field names are provided */
        if (w->cfg.field_count > 0) {
            for (size_t i = 0; i < w->cfg.field_count; i++) {
                if (i > 0) fputc(w->cfg.delimiter, w->fp);
                if (w->cfg.field_names[i]) {
                    fputs(w->cfg.field_names[i], w->fp);
                }
            }
            fputc('\n', w->fp);
        }
        break;

    case TDP_FORMAT_JSON:
        fputs(w->cfg.pretty_json ? "[\n" : "[", w->fp);
        break;

    case TDP_FORMAT_BINARY:
        /* Write a simple header: magic + field count */
        {
            uint32_t magic = 0x54445042; /* "TDPB" */
            uint32_t fc    = (uint32_t)w->cfg.field_count;
            fwrite(&magic, sizeof(magic), 1, w->fp);
            fwrite(&fc, sizeof(fc), 1, w->fp);
        }
        break;

    default:
        return TDP_ERR_UNSUPPORTED;
    }

    return TDP_OK;
}

tdp_error_t writer_write_record(writer_t *w, const tdp_record_t *record)
{
    if (!w || !record) return TDP_ERR_NULL_PTR;

    char buf[TDP_MAX_FIELD_VALUE];

    switch (w->cfg.format) {
    case TDP_FORMAT_CSV:
        for (size_t i = 0; i < record->field_count; i++) {
            if (i > 0) fputc(w->cfg.delimiter, w->fp);
            int n = field_value_to_string(&record->fields[i], buf, sizeof(buf));
            if (n > 0) {
                write_csv_field(w->fp, buf, (size_t)n, w->cfg.delimiter);
            }
        }
        fputc('\n', w->fp);
        break;

    case TDP_FORMAT_JSON: {
        if (w->rows_written > 0) {
            fputs(w->cfg.pretty_json ? ",\n" : ",", w->fp);
        }

        const char *indent = w->cfg.pretty_json ? "  " : "";
        const char *nl     = w->cfg.pretty_json ? "\n" : "";
        const char *sep    = w->cfg.pretty_json ? ": " : ":";

        fprintf(w->fp, "%s{%s", indent, nl);

        for (size_t i = 0; i < record->field_count; i++) {
            if (i > 0) fprintf(w->fp, ",%s", nl);

            /* Field name */
            const char *fname = (i < w->cfg.field_count && w->cfg.field_names[i])
                                    ? w->cfg.field_names[i] : "field";
            if (w->cfg.pretty_json) fputs("    ", w->fp);
            write_json_string(w->fp, fname, strlen(fname));
            fputs(sep, w->fp);

            /* Field value */
            const tdp_value_t *val = &record->fields[i];
            switch (val->type) {
            case TDP_FIELD_INTEGER:
                fprintf(w->fp, "%" PRId64, val->v.int_val);
                break;
            case TDP_FIELD_FLOAT:
                fprintf(w->fp, "%.2f", val->v.flt_val);
                break;
            default: {
                int n = field_value_to_string(val, buf, sizeof(buf));
                if (n < 0) n = 0;
                write_json_string(w->fp, buf, (size_t)n);
                break;
            }
            }
        }

        fprintf(w->fp, "%s%s}", nl, indent);
        break;
    }

    case TDP_FORMAT_BINARY:
        /* Simple binary: uint16 field_count, then per field: uint8 type + data */
        {
            uint16_t fc = (uint16_t)record->field_count;
            fwrite(&fc, sizeof(fc), 1, w->fp);
            for (size_t i = 0; i < record->field_count; i++) {
                uint8_t type = (uint8_t)record->fields[i].type;
                fwrite(&type, 1, 1, w->fp);
                int n = field_value_to_string(&record->fields[i], buf, sizeof(buf));
                if (n < 0) n = 0;
                uint16_t slen = (uint16_t)n;
                fwrite(&slen, sizeof(slen), 1, w->fp);
                fwrite(buf, 1, (size_t)n, w->fp);
            }
        }
        break;

    default:
        return TDP_ERR_UNSUPPORTED;
    }

    w->rows_written++;
    return TDP_OK;
}

tdp_error_t writer_end(writer_t *w)
{
    if (!w) return TDP_ERR_NULL_PTR;

    switch (w->cfg.format) {
    case TDP_FORMAT_JSON:
        fputs(w->cfg.pretty_json ? "\n]\n" : "]", w->fp);
        break;
    default:
        break;
    }

    fflush(w->fp);
    return TDP_OK;
}

void writer_destroy(writer_t *w)
{
    if (!w) return;
    /* Do NOT close w->fp – caller owns it */
    free(w);
}
