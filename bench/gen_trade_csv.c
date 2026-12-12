/**
 * gen_trade_csv.c -- Deterministic synthetic customs trade CSV generator.
 *
 * Usage: gen_trade_csv <rows> <output.csv> [seed]
 *
 * Writes a header plus <rows> data rows with 11 columns. About 1 in 4 rows
 * has a quoted importer name containing a comma, and about 1 in 10 has a
 * quoted description with escaped ("") quotes, so the parser's quoted-field
 * path is exercised. Output is byte-identical for the same rows and seed.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define NCOLS 11

static uint64_t rng_state;

static uint64_t rng_next(void)
{
    /* xorshift64* */
    rng_state ^= rng_state >> 12;
    rng_state ^= rng_state << 25;
    rng_state ^= rng_state >> 27;
    return rng_state * 2685821657736338717ULL;
}

static unsigned rng_range(unsigned n) { return (unsigned)(rng_next() % n); }

static const char *COUNTRIES[] = {
    "AZ", "TR", "GE", "RU", "KZ", "CN", "DE", "IT", "US", "IR", "UZ", "TM",
    "AE", "IN", "KR", "JP", "FR", "NL", "PL", "UA"
};
static const char *UNITS[] = { "KGM", "PCE", "LTR", "MTR", "TNE", "SET" };
static const char *CURRENCIES[] = { "USD", "EUR", "AZN", "RUB", "TRY", "CNY" };
static const char *COMPANIES[] = {
    "Caspian Trade", "Baku Logistics", "Silk Road Imports", "Ganja Agro",
    "Sumgait Chemicals", "Absheron Foods", "Kura Textiles", "Shirvan Metals"
};
static const char *SUFFIXES[] = { "LLC", "Ltd", "OJSC", "CJSC" };
static const char *GOODS[] = {
    "laptop computers", "cotton t-shirts", "frozen fish fillets",
    "steel pipes", "olive oil", "passenger car tyres", "mobile phones",
    "fresh apples", "polyethylene granules", "wooden furniture"
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s <rows> <output.csv> [seed]\n", argv[0]);
        return 1;
    }
    long rows = strtol(argv[1], NULL, 10);
    rng_state = argc > 3 ? strtoull(argv[3], NULL, 10) : 42ULL;
    if (rng_state == 0) rng_state = 42ULL;

    FILE *fp = fopen(argv[2], "w");
    if (!fp) { perror("fopen"); return 1; }
    static char iobuf[1 << 20];
    setvbuf(fp, iobuf, _IOFBF, sizeof(iobuf));

    fputs("decl_id,decl_date,hs_code,origin,destination,importer,"
          "description,quantity,unit,value,currency\n", fp);

    for (long i = 0; i < rows; i++) {
        unsigned year = 2020 + rng_range(6), month = 1 + rng_range(12),
                 day = 1 + rng_range(28);
        unsigned hs = 10000000u + rng_range(89999999u);
        const char *org = COUNTRIES[rng_range(COUNT(COUNTRIES))];
        const char *dst = COUNTRIES[rng_range(COUNT(COUNTRIES))];
        const char *co  = COMPANIES[rng_range(COUNT(COMPANIES))];
        const char *suf = SUFFIXES[rng_range(COUNT(SUFFIXES))];
        const char *gd  = GOODS[rng_range(COUNT(GOODS))];
        unsigned qty = 1 + rng_range(100000);
        unsigned cents = rng_range(500000000u);

        fprintf(fp, "AZ%04u%09ld,%04u-%02u-%02u,%08u,%s,%s,",
                year, i, year, month, day, hs, org, dst);

        if (rng_range(4) == 0) fprintf(fp, "\"%s, %s\",", co, suf);
        else                   fprintf(fp, "%s %s,", co, suf);

        if (rng_range(10) == 0) fprintf(fp, "\"%s, grade \"\"A\"\"\",", gd);
        else                    fprintf(fp, "%s,", gd);

        fprintf(fp, "%u,%s,%u.%02u,%s\n", qty,
                UNITS[rng_range(COUNT(UNITS))], cents / 100, cents % 100,
                CURRENCIES[rng_range(COUNT(CURRENCIES))]);
    }

    if (fclose(fp) != 0) { perror("fclose"); return 1; }
    /* Machine-readable summary for bench_csv: rows incl. header, columns. */
    printf("%ld %d\n", rows + 1, NCOLS);
    return 0;
}
