/**
 * @file mmap_reader.c
 * @brief Memory-mapped file reader implementation.
 */

#include "mmap_reader.h"
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

tdp_error_t mmap_reader_open(const char *path, mmap_reader_t *reader)
{
    if (!path || !reader) return TDP_ERR_NULL_PTR;

    memset(reader, 0, sizeof(*reader));
    reader->fd = -1;

    int fd = open(path, O_RDONLY);
    if (fd < 0) return TDP_ERR_IO;

    struct stat st;
    if (fstat(fd, &st) < 0) {
        close(fd);
        return TDP_ERR_IO;
    }

    size_t size = (size_t)st.st_size;

    if (size == 0) {
        /* Empty file – valid but nothing to map */
        reader->data = NULL;
        reader->size = 0;
        reader->fd   = fd;
        return TDP_OK;
    }

    void *mapped = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (mapped == MAP_FAILED) {
        close(fd);
        return TDP_ERR_MMAP;
    }

    /* Hint the kernel we'll read sequentially */
#ifdef MADV_SEQUENTIAL
    madvise(mapped, size, MADV_SEQUENTIAL);
#endif

    reader->data = mapped;
    reader->size = size;
    reader->fd   = fd;
    return TDP_OK;
}

void mmap_reader_close(mmap_reader_t *reader)
{
    if (!reader) return;

    if (reader->data && reader->size > 0) {
        munmap((void *)reader->data, reader->size);
    }
    if (reader->fd >= 0) {
        close(reader->fd);
    }

    reader->data = NULL;
    reader->size = 0;
    reader->fd   = -1;
}

tdp_strview_t mmap_reader_view(const mmap_reader_t *reader)
{
    if (!reader || !reader->data) {
        return TDP_SV_LEN(NULL, 0);
    }
    return TDP_SV_LEN(reader->data, reader->size);
}

tdp_strview_t mmap_reader_slice(const mmap_reader_t *reader,
                                size_t offset, size_t len)
{
    if (!reader || !reader->data || offset >= reader->size) {
        return TDP_SV_LEN(NULL, 0);
    }
    if (offset + len > reader->size) {
        len = reader->size - offset;
    }
    return TDP_SV_LEN(reader->data + offset, len);
}
