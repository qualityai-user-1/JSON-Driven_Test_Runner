#ifndef REPORT_H
#define REPORT_H
#include <stdio.h>
#include "runner.h"

void print_report(const Result *results, int count);
void write_html(FILE *file, const Result *results, int count);

#endif
