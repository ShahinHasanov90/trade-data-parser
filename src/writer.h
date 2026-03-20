/**
 * @file writer.h
 * @brief Output writer for CSV, JSON, and binary formats.
 *
 * Writes parsed records to an output stream in one of the supported formats.
 */

#ifndef TRADE_PARSER_WRITER_H
#define TRADE_PARSER_WRITER_H

#include "../include/common.h"
#include <stdio.h>

/* ---------------------------------------------------------------------------
 * Types
 * ------------------------------------------------------------------------ */

/**
 * Writer configuration.
 */
typedef struct {
    tdp_format_t     format;        /**< Output format */
    char             delimiter;     /**< CSV delimiter (default ',') */
    bool             pretty_json;   /**< Pretty-print JSON output */
    const char      *field_names[TDP_MAX_FIELDS]; /**< Column names for header */
    size_t           field_count;   /**< Number of field names */
} writer_config_t;

/**
 * Writer handle (opaque).
 */
typedef struct writer writer_t;

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/**
 * Return a writer_config_t with sensible defaults (CSV, comma delimiter).
 */
writer_config_t writer_config_default(void);

/**
 * Create a writer that writes to a FILE stream.
 *
 * @param cfg   Writer configuration.
 * @param fp    Output stream (must remain valid for the writer's lifetime).
 * @param out   Receives the new writer handle.
 * @return TDP_OK on success.
 */
tdp_error_t writer_create(const writer_config_t *cfg, FILE *fp, writer_t **out);

/**
 * Write the header row (CSV) or opening tokens (JSON array).
 *
 * @param w  Writer handle.
 * @return TDP_OK on success.
 */
tdp_error_t writer_begin(writer_t *w);

/**
 * Write a single record.
 *
 * @param w       Writer handle.
 * @param record  Record to write.
 * @return TDP_OK on success.
 */
tdp_error_t writer_write_record(writer_t *w, const tdp_record_t *record);

/**
 * Write closing tokens (JSON array close bracket, etc.) and flush.
 *
 * @param w  Writer handle.
 * @return TDP_OK on success.
 */
tdp_error_t writer_end(writer_t *w);

/**
 * Destroy a writer and free all associated memory.
 * Does NOT close the underlying FILE stream.
 */
void writer_destroy(writer_t *w);

#endif /* TRADE_PARSER_WRITER_H */
