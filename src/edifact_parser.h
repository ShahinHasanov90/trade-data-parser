/**
 * @file edifact_parser.h
 * @brief Simple EDIFACT/CUSCAR message segment parser.
 *
 * Parses UN/EDIFACT-like messages used in customs declarations.
 * Supports UNH/UNT message delimiters, segment extraction, and
 * composite data element splitting.
 */

#ifndef TRADE_PARSER_EDIFACT_PARSER_H
#define TRADE_PARSER_EDIFACT_PARSER_H

#include "../include/common.h"

/* ---------------------------------------------------------------------------
 * Constants
 * ------------------------------------------------------------------------ */
#define EDIFACT_MAX_SEGMENTS      256
#define EDIFACT_MAX_ELEMENTS       32
#define EDIFACT_MAX_COMPONENTS     16

/* ---------------------------------------------------------------------------
 * Types
 * ------------------------------------------------------------------------ */

/**
 * A single data element within a segment.
 */
typedef struct {
    tdp_strview_t components[EDIFACT_MAX_COMPONENTS];
    size_t        component_count;
} edifact_element_t;

/**
 * A parsed EDIFACT segment (e.g., UNH, BGM, LOC, UNT).
 */
typedef struct {
    char               tag[4];    /**< Segment tag (3 characters + NUL) */
    edifact_element_t  elements[EDIFACT_MAX_ELEMENTS];
    size_t             element_count;
} edifact_segment_t;

/**
 * A parsed EDIFACT message (everything between UNH and UNT).
 */
typedef struct {
    edifact_segment_t  segments[EDIFACT_MAX_SEGMENTS];
    size_t             segment_count;
    tdp_strview_t      msg_ref;      /**< Message reference number */
    tdp_strview_t      msg_type;     /**< Message type identifier */
} edifact_message_t;

/**
 * EDIFACT parser configuration.
 */
typedef struct {
    char segment_terminator;   /**< Default: '\'' */
    char element_separator;    /**< Default: '+'  */
    char component_separator;  /**< Default: ':'  */
    char escape_char;          /**< Default: '?'  */
} edifact_config_t;

/**
 * Callback invoked per parsed segment.
 */
typedef tdp_error_t (*edifact_segment_cb)(const edifact_segment_t *seg,
                                          void *ctx);

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/**
 * Return an edifact_config_t with standard EDIFACT delimiters.
 */
edifact_config_t edifact_config_default(void);

/**
 * Parse a buffer containing one or more EDIFACT messages.
 *
 * @param cfg       Parser configuration.
 * @param data      Input buffer.
 * @param len       Length of data in bytes.
 * @param messages  Output array (caller frees with free()).
 * @param msg_count Number of messages parsed.
 * @return TDP_OK on success.
 */
tdp_error_t edifact_parse_buffer(const edifact_config_t *cfg,
                                 const char *data, size_t len,
                                 edifact_message_t **messages,
                                 size_t *msg_count);

/**
 * Parse a single segment string.
 *
 * @param cfg   Parser configuration.
 * @param data  Segment text (without terminator).
 * @param len   Length of data.
 * @param seg   Output segment.
 * @return TDP_OK on success.
 */
tdp_error_t edifact_parse_segment(const edifact_config_t *cfg,
                                  const char *data, size_t len,
                                  edifact_segment_t *seg);

/**
 * Extract segments matching a given tag from a message.
 *
 * @param msg       Parsed message.
 * @param tag       Segment tag to match (e.g., "LOC").
 * @param out       Output array of segment pointers.
 * @param max_out   Maximum number of results.
 * @param count     Actual number of matches.
 * @return TDP_OK on success.
 */
tdp_error_t edifact_find_segments(const edifact_message_t *msg,
                                  const char *tag,
                                  const edifact_segment_t **out,
                                  size_t max_out, size_t *count);

/**
 * Get a specific data element from a segment.
 *
 * @param seg       Parsed segment.
 * @param index     Zero-based element index.
 * @param element   Output element.
 * @return TDP_OK on success, TDP_ERR_INVALID_FIELD if index is out of range.
 */
tdp_error_t edifact_get_element(const edifact_segment_t *seg, size_t index,
                                edifact_element_t *element);

#endif /* TRADE_PARSER_EDIFACT_PARSER_H */
