/**
 * @file edifact_parser.c
 * @brief Simple EDIFACT/CUSCAR message segment parser implementation.
 */

#include "edifact_parser.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------------------------------------------------------------------------
 * Default configuration
 * ------------------------------------------------------------------------ */

edifact_config_t edifact_config_default(void)
{
    edifact_config_t cfg;
    cfg.segment_terminator = '\'';
    cfg.element_separator  = '+';
    cfg.component_separator = ':';
    cfg.escape_char        = '?';
    return cfg;
}

/* ---------------------------------------------------------------------------
 * Segment parsing
 * ------------------------------------------------------------------------ */

tdp_error_t edifact_parse_segment(const edifact_config_t *cfg,
                                  const char *data, size_t len,
                                  edifact_segment_t *seg)
{
    if (!cfg || !data || !seg) return TDP_ERR_NULL_PTR;

    memset(seg, 0, sizeof(*seg));

    /* Skip leading whitespace */
    while (len > 0 && isspace((unsigned char)*data)) {
        data++;
        len--;
    }
    if (len == 0) return TDP_ERR_PARSE;

    /* Extract tag (first element before the separator) */
    size_t tag_end = 0;
    while (tag_end < len && data[tag_end] != cfg->element_separator) {
        tag_end++;
    }
    if (tag_end == 0 || tag_end > 3) return TDP_ERR_PARSE;
    memcpy(seg->tag, data, tag_end);
    seg->tag[tag_end] = '\0';

    /* Parse data elements */
    size_t pos = tag_end;
    size_t elem_idx = 0;

    while (pos < len && elem_idx < EDIFACT_MAX_ELEMENTS) {
        if (data[pos] != cfg->element_separator) {
            pos++;
            continue;
        }
        pos++; /* Skip separator */

        edifact_element_t *elem = &seg->elements[elem_idx];
        elem->component_count = 0;

        /* Parse components within this element */
        const char *comp_start = data + pos;
        size_t comp_idx = 0;
        bool escaped = false;

        while (pos <= len && comp_idx < EDIFACT_MAX_COMPONENTS) {
            bool at_end  = (pos == len);
            bool is_sep  = !at_end && !escaped && (data[pos] == cfg->element_separator);
            bool is_comp = !at_end && !escaped && (data[pos] == cfg->component_separator);

            if (at_end || is_sep || is_comp) {
                elem->components[comp_idx] = TDP_SV_LEN(comp_start,
                                                         (data + pos) - comp_start);
                comp_idx++;

                if (at_end || is_sep) break;

                /* Component separator: advance to next component */
                pos++;
                comp_start = data + pos;
                continue;
            }

            if (!at_end && data[pos] == cfg->escape_char) {
                escaped = true;
                pos++;
                continue;
            }

            escaped = false;
            pos++;
        }

        elem->component_count = comp_idx;
        elem_idx++;
    }

    seg->element_count = elem_idx;
    return TDP_OK;
}

/* ---------------------------------------------------------------------------
 * Buffer parsing (multiple messages)
 * ------------------------------------------------------------------------ */

tdp_error_t edifact_parse_buffer(const edifact_config_t *cfg,
                                 const char *data, size_t len,
                                 edifact_message_t **messages,
                                 size_t *msg_count)
{
    if (!cfg || !data || !messages || !msg_count)
        return TDP_ERR_NULL_PTR;

    /* First pass: count messages (UNH segments) */
    size_t est_msgs = 0;
    for (size_t i = 0; i + 3 < len; i++) {
        if (data[i] == 'U' && data[i + 1] == 'N' && data[i + 2] == 'H' &&
            data[i + 3] == cfg->element_separator) {
            est_msgs++;
        }
    }
    if (est_msgs == 0) est_msgs = 1; /* At least one for standalone segments */

    edifact_message_t *msgs = calloc(est_msgs, sizeof(*msgs));
    if (!msgs) return TDP_ERR_ALLOC;

    size_t mcount = 0;
    edifact_message_t *cur_msg = NULL;

    /* Split by segment terminator and parse each segment */
    const char *seg_start = data;
    for (size_t i = 0; i <= len; i++) {
        bool at_end = (i == len);
        bool is_term = !at_end && (data[i] == cfg->segment_terminator);
        /* Also handle newline as optional segment boundary */

        if (!at_end && !is_term) continue;

        size_t seg_len = (data + i) - seg_start;

        /* Trim whitespace */
        while (seg_len > 0 && isspace((unsigned char)*seg_start)) {
            seg_start++;
            seg_len--;
        }
        while (seg_len > 0 && isspace((unsigned char)seg_start[seg_len - 1])) {
            seg_len--;
        }

        if (seg_len == 0) {
            seg_start = data + i + 1;
            continue;
        }

        edifact_segment_t seg;
        tdp_error_t err = edifact_parse_segment(cfg, seg_start, seg_len, &seg);
        if (err != TDP_OK) {
            seg_start = data + i + 1;
            continue;
        }

        /* Handle message structure */
        if (strcmp(seg.tag, "UNH") == 0) {
            if (mcount >= est_msgs) {
                /* Grow array */
                size_t new_cap = est_msgs * 2;
                edifact_message_t *tmp = realloc(msgs, new_cap * sizeof(*tmp));
                if (!tmp) { free(msgs); return TDP_ERR_ALLOC; }
                msgs = tmp;
                memset(msgs + est_msgs, 0, (new_cap - est_msgs) * sizeof(*msgs));
                est_msgs = new_cap;
            }
            cur_msg = &msgs[mcount];
            memset(cur_msg, 0, sizeof(*cur_msg));

            /* Extract message reference from first element */
            if (seg.element_count > 0 && seg.elements[0].component_count > 0) {
                cur_msg->msg_ref = seg.elements[0].components[0];
            }
            /* Extract message type from second element */
            if (seg.element_count > 1 && seg.elements[1].component_count > 0) {
                cur_msg->msg_type = seg.elements[1].components[0];
            }
        }

        if (!cur_msg) {
            /* Segments outside UNH..UNT: create an implicit message */
            cur_msg = &msgs[mcount];
            memset(cur_msg, 0, sizeof(*cur_msg));
        }

        if (cur_msg->segment_count < EDIFACT_MAX_SEGMENTS) {
            cur_msg->segments[cur_msg->segment_count++] = seg;
        }

        if (strcmp(seg.tag, "UNT") == 0) {
            mcount++;
            cur_msg = NULL;
        }

        seg_start = data + i + 1;
    }

    /* If we ended without UNT, still count the implicit message */
    if (cur_msg && cur_msg->segment_count > 0) {
        mcount++;
    }

    *messages  = msgs;
    *msg_count = mcount;
    return TDP_OK;
}

/* ---------------------------------------------------------------------------
 * Query helpers
 * ------------------------------------------------------------------------ */

tdp_error_t edifact_find_segments(const edifact_message_t *msg,
                                  const char *tag,
                                  const edifact_segment_t **out,
                                  size_t max_out, size_t *count)
{
    if (!msg || !tag || !out || !count) return TDP_ERR_NULL_PTR;

    size_t found = 0;
    for (size_t i = 0; i < msg->segment_count && found < max_out; i++) {
        if (strcmp(msg->segments[i].tag, tag) == 0) {
            out[found++] = &msg->segments[i];
        }
    }
    *count = found;
    return TDP_OK;
}

tdp_error_t edifact_get_element(const edifact_segment_t *seg, size_t index,
                                edifact_element_t *element)
{
    if (!seg || !element) return TDP_ERR_NULL_PTR;
    if (index >= seg->element_count) return TDP_ERR_INVALID_FIELD;
    *element = seg->elements[index];
    return TDP_OK;
}
