#include "report.h"

static const char *NAMES[] = { "PASS", "FAIL", "ERR ", "SKIP" };

void print_report(const Result *results, int count) {
    int totals[4] = { 0 };
    for (int i = 0; i < count; i++) {
        const Result *r = &results[i];
        totals[r->status]++;
        printf("[%s] %s  %s", NAMES[r->status], r->id, r->name);
        if (r->status == PASSED && r->attempts > 1) printf("  (flaky)");
        printf("\n");
        if (r->status == FAILED || r->status == ERRORED) {
            printf("       %s\n", r->message);
        }
    }
    printf("--------------------------------------------------\n");
    printf("total %d | passed %d | failed %d | error %d | skipped %d\n",
           count, totals[PASSED], totals[FAILED],
           totals[ERRORED], totals[SKIPPED]);
}

static void escaped(FILE *file, const char *text) {
    for (; *text; text++) {
        if (*text == '&') fputs("&amp;", file);
        else if (*text == '<') fputs("&lt;", file);
        else if (*text == '>') fputs("&gt;", file);
        else fputc(*text, file);
    }
}

void write_html(FILE *file, const Result *results, int count) {
    fputs("<!doctype html>\n<meta charset=\"utf-8\">\n"
          "<title>TestPilot report</title>\n<table border=\"1\">\n"
          "<tr><th>ID</th><th>Name</th><th>Status</th>"
          "<th>Message</th></tr>\n", file);
    for (int i = 0; i < count; i++) {
        const char *cells[] = { results[i].id, results[i].name,
                                NAMES[results[i].status],
                                results[i].message };
        fputs("<tr>", file);
        for (int c = 0; c < 4; c++) {
            fputs("<td>", file);
            escaped(file, cells[c]);
            fputs("</td>", file);
        }
        fputs("</tr>\n", file);
    }
    fputs("</table>\n", file);
}
