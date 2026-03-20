/**
 * Trade Data Parser - CLI Entry Point
 * Convert between customs data formats, validate, extract fields.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "csv_parser.h"
#include "field.h"

static void print_usage(const char *prog) {
    fprintf(stderr, "Usage: %s <command> [options] <input>\n\n", prog);
    fprintf(stderr, "Commands:\n");
    fprintf(stderr, "  parse-csv    Parse CSV trade data\n");
    fprintf(stderr, "  parse-fixed  Parse fixed-width format\n");
    fprintf(stderr, "  validate     Validate field formats\n");
    fprintf(stderr, "  convert      Convert between formats\n\n");
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -d <char>    CSV delimiter (default: ',')\n");
    fprintf(stderr, "  -o <file>    Output file (default: stdout)\n");
    fprintf(stderr, "  -f <format>  Output format: csv, json\n");
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    const char *command = argv[1];
    const char *input_file = argv[argc - 1];

    if (strcmp(command, "parse-csv") == 0) {
        printf("Parsing CSV: %s\n", input_file);
        /* CSV parsing implementation */
        return 0;
    } else if (strcmp(command, "validate") == 0) {
        printf("Validating: %s\n", input_file);
        return 0;
    } else {
        fprintf(stderr, "Unknown command: %s\n", command);
        print_usage(argv[0]);
        return 1;
    }
}
