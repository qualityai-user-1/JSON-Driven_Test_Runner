#ifndef ACTIONS_H
#define ACTIONS_H
#include "json.h"

typedef enum { PASSED, FAILED, ERRORED, SKIPPED } Status;

typedef struct {
    Pool *pool;
    Json **args;
    int argc;
    char message[256];
} Call;

/* Returns PASSED, FAILED or ERRORED, and sets *out on success. */
Status run_action(const char *name, Call *call, Json **out);

#endif
