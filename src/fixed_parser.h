/**
 * @file fixed_parser.h
 * @brief Fixed-width format parser with configurable field definitions.
 *
 * Each field is defined by a name, start position, length, and type.
 * Supports loading definitions from a configuration file.
 */

#ifndef TRADE_PARSER_FIXED_PARSER_H
#define TRADE_PARSER_FIXED_PARSER_H

#include "../include/common.h"

/* ---------------------------------------------------------------------------
 * Types
 * ------------------------------------------------------------------------ */

/**
 * Fixed-width parser configuration.
 */
typedef struct {
    tdp_field_def_t *fields;       /**< Array of field definitions */
    size_t           field_count;  /**< Number of fields */
    size_t           record_len;   /**< Expected record length (bytes per line) */
    bool             trim_spaces;  /**< Trim trailing spaces from fields */
} fixed_config_t;

/**
 * Callback invoked per parsed record.
 *
 * @param record  Parsed record.
 * @param row     Zero-based row index.
 * @param ctx     User context.
 * @return TDP_OK to continue.
 */
typedef tdp_error_t (*fixed_record_cb)(const tdp_record_t *record,
                                       size_t row, void *ctx);

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/**
 * Load field definitions from a configuration file.
 *
 * Config file format (one field per line):
 *   name  start  length  type
 *
 * @param path   Path to the configuration file.
 * @param cfg    Output configuration (caller must call fixed_config_free).
 * @return TDP_OK on success.
 */
tdp_error_t fixed_config_load(const char *path, fixed_config_t *cfg);

/**
 * Build a fixed_config_t from an array of field definitions.
 *
 * @param defs        Array of field definitions (copied internally).
 * @param count       Number of definitions.
 * @param record_len  Expected record length (0 to auto-calculate).
 * @param cfg         Output configuration.
 * @return TDP_OK on success.
 */
tdp_error_t fixed_config_create(const tdp_field_def_t *defs, size_t count,
                                size_t record_len, fixed_config_t *cfg);

/**
 * Free memory held by a fixed_config_t.
 */
void fixed_config_free(fixed_config_t *cfg);

/**
 * Parse a buffer of fixed-width records.
 *
 * @param cfg         Field definitions and record length.
 * @param data        Pointer to the data buffer.
 * @param len         Length in bytes.
 * @param cb          Per-record callback (may be NULL).
 * @param ctx         User context passed to cb.
 * @param records     Output array (may be NULL if using callback only).
 * @param record_count Output count (may be NULL).
 * @return TDP_OK on success.
 */
tdp_error_t fixed_parse_buffer(const fixed_config_t *cfg,
                               const char *data, size_t len,
                               fixed_record_cb cb, void *ctx,
                               tdp_record_t **records, size_t *record_count);

/**
 * Parse a single line into a record.
 *
 * @param cfg     Field definitions.
 * @param line    Pointer to the line data.
 * @param len     Length of the line.
 * @param record  Output record.
 * @return TDP_OK on success.
 */
tdp_error_t fixed_parse_line(const fixed_config_t *cfg,
                             const char *line, size_t len,
                             tdp_record_t *record);

#endif /* TRADE_PARSER_FIXED_PARSER_H */
