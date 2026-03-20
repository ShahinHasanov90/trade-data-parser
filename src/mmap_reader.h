/**
 * @file mmap_reader.h
 * @brief Memory-mapped file reader for zero-copy parsing.
 *
 * Maps an entire file into the process address space so parsers can
 * operate directly on the mapped region without copying data.
 */

#ifndef TRADE_PARSER_MMAP_READER_H
#define TRADE_PARSER_MMAP_READER_H

#include "../include/common.h"

/* ---------------------------------------------------------------------------
 * Types
 * ------------------------------------------------------------------------ */

/**
 * Memory-mapped file handle.
 */
typedef struct {
    const char *data;   /**< Pointer to the mapped data */
    size_t      size;   /**< Size of the mapped region in bytes */
    int         fd;     /**< File descriptor (internal use) */
} mmap_reader_t;

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/**
 * Open and memory-map a file.
 *
 * @param path    Path to the file.
 * @param reader  Output reader handle.
 * @return TDP_OK on success, TDP_ERR_IO or TDP_ERR_MMAP on failure.
 */
tdp_error_t mmap_reader_open(const char *path, mmap_reader_t *reader);

/**
 * Close the memory-mapped file and release resources.
 *
 * @param reader  Reader handle to close.
 */
void mmap_reader_close(mmap_reader_t *reader);

/**
 * Get a string view of the entire mapped region.
 *
 * @param reader  Reader handle.
 * @return String view spanning the entire file.
 */
tdp_strview_t mmap_reader_view(const mmap_reader_t *reader);

/**
 * Get a string view of a sub-range within the mapped region.
 *
 * @param reader  Reader handle.
 * @param offset  Byte offset from the start.
 * @param len     Number of bytes.
 * @return String view of the sub-range (empty if out of bounds).
 */
tdp_strview_t mmap_reader_slice(const mmap_reader_t *reader,
                                size_t offset, size_t len);

#endif /* TRADE_PARSER_MMAP_READER_H */
