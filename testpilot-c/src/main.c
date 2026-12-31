#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "report.h"

static char *read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) return NULL;
    char *text = NULL;
    size_t length = 0, got;
    char chunk[4096];
    while ((got = fread(chunk, 1, sizeof chunk, file)) > 0) {
        char *bigger = realloc(text, length + got + 1);
        if (!bigger) break;
        text = bigger;
        memcpy(text + length, chunk, got);
        length += got;
        text[length] = '\0';
    }
    fclose(file);
    return text;
}

static int usage(void) {
    fputs("Usage: testpilot <suite.json> [--fail-fast] [--html file]\n",
          stderr);
    return 2;
}

static int execute(const Json *suite, int fail_fast, const char *html) {
    int count = count_cases(suite);
    Result *results = calloc((size_t)count, sizeof *results);
    if (!results) return 2;
    run_suite(suite, fail_fast, results);
    print_report(results, count);

    int code = 0;
    for (int i = 0; i < count; i++) {
        if (results[i].status == FAILED || results[i].status == ERRORED) {
            code = 1;
        }
    }
    if (html) {
        FILE *file = fopen(html, "w");
        if (file) {
            write_html(file, results, count);
            fclose(file);
        } else {
            perror(html);
            code = 2;
        }
    }
    free(results);
    return code;
}

int main(int argc, char **argv) {
    int fail_fast = 0;
    const char *html = NULL;
    if (argc < 2) return usage();
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--fail-fast") == 0) fail_fast = 1;
        else if (strcmp(argv[i], "--html") == 0 && i + 1 < argc) {
            html = argv[++i];
        } else return usage();
    }

    char *text = read_file(argv[1]);
    if (!text) {
        fprintf(stderr, "Error: cannot read %s\n", argv[1]);
        return 2;
    }
    Pool pool = { NULL };
    const Json *suite = json_parse(&pool, text);
    const char *problem = suite ? validate_suite(suite) : "Invalid JSON";
    int code = 2;
    if (problem) fprintf(stderr, "Error: %s\n", problem);
    else code = execute(suite, fail_fast, html);
    pool_free(&pool);
    free(text);
    return code;
}
