#ifndef RUNNER_H
#define RUNNER_H
#include "actions.h"

typedef struct {
    const char *id;
    const char *name;
    Status status;
    int attempts;
    char message[320];
} Result;

/* Returns NULL if the suite is valid, otherwise a reason. */
const char *validate_suite(const Json *suite);
int count_cases(const Json *suite);
Result run_case(const Json *test_case);
void run_suite(const Json *suite, int fail_fast, Result *results);

#endif
