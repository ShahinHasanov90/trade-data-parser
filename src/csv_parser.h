/**
 * @file csv_parser.h
 * @brief RFC 4180 compliant CSV parser with streaming callback API.
 *
 * Features:
 *  - Quoted field support (embedded delimiters, newlines, escaped quotes)
 *  - Custom delimiter character
 *  - Streaming callback API for processing files larger than RAM
 *  - Field type inference
 */

#ifndef TRADE_PARSER_CSV_PARSER_H
#define TRADE_PARSER_CSV_PARSER_H

#include "../include/common.h"

/* ---------------------------------------------------------------------------
 * Types
 * ------------------------------------------------------------------------ */

/**
 * Callback invoked once per field during parsing.
 *
 * @param field   String view of the raw field value (unquoted).
 * @param row     Zero-based row index.
 * @param col     Zero-based column index.
 * @param ctx     User-supplied context pointer.
 * @return TDP_OK to continue, any other code to abort.
 */
typedef tdp_error_t (*csv_field_cb)(tdp_strview_t field, size_t row,
                                    size_t col, void *ctx);

/**
 * Callback invoked at the end of each row.
 *
 * @param row     Zero-based row index.
 * @param cols    Number of columns in this row.
 * @param ctx     User-supplied context pointer.
 * @return TDP_OK to continue, any other code to abort.
 */
typedef tdp_error_t (*csv_row_cb)(size_t row, size_t cols, void *ctx);

/**
 * CSV parser configuration.
 */
typedef struct {
    char          delimiter;       /**< Field delimiter (default ',') */
    char          quote_char;      /**< Quote character  (default '"') */
    bool          has_header;      /**< First row is a header row */
    bool          trim_spaces;     /**< Trim leading/trailing spaces from fields */
    csv_field_cb  on_field;        /**< Per-field callback (optional) */
    csv_row_cb    on_row;          /**< Per-row callback (optional) */
    void         *user_ctx;        /**< Passed to callbacks */
} csv_config_t;

/**
 * CSV parser state (opaque to callers, managed via the API below).
 */
typedef struct csv_parser csv_parser_t;

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/**
 * Return a csv_config_t with sensible defaults.
 */
csv_config_t csv_config_default(void);

/**
 * Create a new CSV parser.
 *
 * @param cfg     Parser configuration (copied internally).
 * @param out     Receives the new parser pointer.
 * @return TDP_OK on success.
 */
tdp_error_t csv_parser_create(const csv_config_t *cfg, csv_parser_t **out);

/**
 * Feed a chunk of data into the parser (streaming).
 *
 * @param parser  Parser instance.
 * @param data    Pointer to the data chunk.
 * @param len     Length in bytes.
 * @return TDP_OK on success, or an error code.
 */
tdp_error_t csv_parser_feed(csv_parser_t *parser, const char *data, size_t len);

/**
 * Signal end of input. Flushes any remaining buffered data.
 *
 * @param parser  Parser instance.
 * @return TDP_OK on success.
 */
tdp_error_t csv_parser_finish(csv_parser_t *parser);

/**
 * Parse a complete buffer in one call.
 *
 * @param cfg   Parser configuration.
 * @param data  Pointer to the full CSV data.
 * @param len   Length of the data in bytes.
 * @return TDP_OK on success.
 */
tdp_error_t csv_parse_buffer(const csv_config_t *cfg, const char *data, size_t len);

/**
 * Parse a complete buffer and collect records into an array.
 *
 * @param cfg         Parser configuration (callbacks are ignored).
 * @param data        Pointer to the full CSV data.
 * @param len         Length of data in bytes.
 * @param records     Output array (caller frees with free()).
 * @param record_count Number of records parsed.
 * @return TDP_OK on success.
 */
tdp_error_t csv_parse_records(const csv_config_t *cfg, const char *data,
                              size_t len, tdp_record_t **records,
                              size_t *record_count);

/**
 * Infer the field type from a string value.
 *
 * @param field  String view of the field value.
 * @return The inferred type.
 */
tdp_field_type_t csv_infer_type(tdp_strview_t field);

/**
 * Destroy a CSV parser and free all associated memory.
 */
void csv_parser_destroy(csv_parser_t *parser);

#endif /* TRADE_PARSER_CSV_PARSER_H */
