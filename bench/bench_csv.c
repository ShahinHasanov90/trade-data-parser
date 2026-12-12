/**
 * bench_csv.c -- Single-threaded CSV parsing throughput benchmark.
 *
 * Usage: bench_csv <file.csv> <runs> <expected_rows_incl_header> <cols>
 *
 * Each run: mmap_reader_open() the file, csv_parse_buffer() over the whole
 * mapping with lightweight per-field/per-row callbacks (count fields, sum
 * field lengths, count rows), then mmap_reader_close(). One untimed warm-up
 * run first, so the file is in the page cache: this measures parsing from
 * memory, not disk read speed.
 *
 * Row and field counts are checked against the expected values on every
 * run; the benchmark fails if the parser produced the wrong result.
 * Prints each run and the median throughput.
 */

#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "csv_parser.h"
#include "mmap_reader.h"

typedef struct {
    size_t fields;
    size_t rows;
    size_t bytes;   /* sum of unquoted field lengths, keeps work observable */
} counters_t;

static tdp_error_t on_field(tdp_strview_t f, size_t row, size_t col, void *ctx)
{
    (void)row; (void)col;
    counters_t *c = ctx;
    c->fields++;
    c->bytes += f.len;
    return TDP_OK;
}

static tdp_error_t on_row(size_t row, size_t cols, void *ctx)
{
    (void)row; (void)cols;
    ((counters_t *)ctx)->rows++;
    return TDP_OK;
}

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static int run_once(const char *path, counters_t *c, size_t *size, double *secs)
{
    csv_config_t cfg = csv_config_default();
    cfg.on_field = on_field;
    cfg.on_row   = on_row;
    cfg.user_ctx = c;

    double t0 = now_sec();
    mmap_reader_t r;
    if (mmap_reader_open(path, &r) != TDP_OK) return -1;
    tdp_error_t err = csv_parse_buffer(&cfg, r.data, r.size);
    *size = r.size;
    mmap_reader_close(&r);
    *secs = now_sec() - t0;
    return err == TDP_OK ? 0 : -1;
}

int main(int argc, char **argv)
{
    if (argc < 5) {
        fprintf(stderr, "usage: %s <file.csv> <runs> <expected_rows> <cols>\n",
                argv[0]);
        return 1;
    }
    const char *path = argv[1];
    int runs = atoi(argv[2]);
    size_t exp_rows = (size_t)strtoull(argv[3], NULL, 10);
    size_t cols = (size_t)strtoull(argv[4], NULL, 10);
    if (runs < 1 || runs > 1000) { fprintf(stderr, "bad runs\n"); return 1; }

    double *t = calloc((size_t)runs, sizeof(double));
    size_t size = 0;
    counters_t c = {0};
    double warm;
    if (run_once(path, &c, &size, &warm) != 0) {
        fprintf(stderr, "parse failed\n");
        return 1;
    }

    for (int i = 0; i < runs; i++) {
        counters_t ci = {0};
        if (run_once(path, &ci, &size, &t[i]) != 0) {
            fprintf(stderr, "parse failed\n");
            return 1;
        }
        if (ci.rows != exp_rows || ci.fields != exp_rows * cols) {
            fprintf(stderr, "wrong result: rows=%zu (want %zu) fields=%zu (want %zu)\n",
                    ci.rows, exp_rows, ci.fields, exp_rows * cols);
            return 1;
        }
        printf("run %d: %.4f s  %.3f GB/s  %.2f M rows/s\n", i + 1, t[i],
               (double)size / t[i] / 1e9, (double)ci.rows / t[i] / 1e6);
    }

    qsort(t, (size_t)runs, sizeof(double), cmp_double);
    double med = runs % 2 ? t[runs / 2] : (t[runs / 2 - 1] + t[runs / 2]) / 2.0;
    printf("file: %zu bytes, %zu rows (incl. header), %zu cols\n",
           size, exp_rows, cols);
    printf("median of %d runs: %.4f s  %.3f GB/s (%.1f MB/s)  %.2f M rows/s\n",
           runs, med, (double)size / med / 1e9, (double)size / med / 1e6,
           (double)exp_rows / med / 1e6);
    free(t);
    return 0;
}
