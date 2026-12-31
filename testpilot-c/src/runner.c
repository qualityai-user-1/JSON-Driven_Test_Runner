#include "runner.h"

#include <stdio.h>
#include <string.h>

#define MAX_ARGS 16
#define MAX_VARS 32

typedef struct {
    const char *name[MAX_VARS];
    Json *value[MAX_VARS];
    int count;
} Vars;

static int is_string(const Json *value) {
    return value && value->type == J_STR;
}

int count_cases(const Json *suite) {
    int n = 0;
    const Json *cases = json_get(suite, "cases");
    while (json_at(cases, n)) n++;
    return n;
}

const char *validate_suite(const Json *suite) {
    const Json *cases = json_get(suite, "cases");
    if (!json_at(cases, 0)) return "Suite has no test cases";
    for (const Json *c = cases->child; c; c = c->next) {
        const Json *id = json_get(c, "id");
        if (!is_string(id) || !is_string(json_get(c, "name"))) {
            return "Each case needs a string id and name";
        }
        const Json *steps = json_get(c, "steps");
        if (!json_at(steps, 0)) return "A case has no steps";
        for (const Json *s = steps->child; s; s = s->next) {
            if (!is_string(json_get(s, "action"))) {
                return "A step has no action";
            }
        }
        const Json *retries = json_get(c, "retries");
        if (retries && (retries->type != J_NUM
                || !(retries->num >= 0 && retries->num <= 100))) {
            return "retries must be 0 to 100";
        }
        for (const Json *other = c->next; other; other = other->next) {
            const Json *next_id = json_get(other, "id");
            if (is_string(next_id) && strcmp(id->str, next_id->str) == 0) {
                return "Duplicate case id";
            }
        }
    }
    return NULL;
}

static Json *lookup(const Vars *vars, const char *name) {
    for (int i = vars->count - 1; i >= 0; i--) {
        if (strcmp(vars->name[i], name) == 0) return vars->value[i];
    }
    return NULL;
}

static Status run_step(const Json *step, Pool *pool, Vars *vars,
                       char *message, size_t size) {
    Json *args[MAX_ARGS];
    Call call = { pool, args, 0, "" };
    const Json *list = json_get(step, "args");

    for (Json *a = list ? list->child : NULL; a; a = a->next) {
        if (call.argc == MAX_ARGS) {
            snprintf(message, size, "too many arguments");
            return ERRORED;
        }
        Json *value = a;
        if (a->type == J_STR && a->str[0] == '$') {
            value = lookup(vars, a->str + 1);
            if (!value) {
                snprintf(message, size, "undefined variable %s", a->str);
                return ERRORED;
            }
        }
        args[call.argc++] = value;
    }

    Json *out = NULL;
    Status status = run_action(json_get(step, "action")->str, &call, &out);
    if (status != PASSED) {
        snprintf(message, size, "%s", call.message);
        return status;
    }

    const Json *save = json_get(step, "save_as");
    if (is_string(save)) {
        if (vars->count == MAX_VARS) {
            snprintf(message, size, "too many variables");
            return ERRORED;
        }
        vars->name[vars->count] = save->str;
        vars->value[vars->count++] = out;
    }
    return PASSED;
}

static Status attempt(const Json *test_case, char *message, size_t size) {
    Pool pool = { NULL };
    Vars vars = { .count = 0 };
    Status status = PASSED;
    int number = 0;
    message[0] = '\0';

    for (const Json *s = json_get(test_case, "steps")->child; s; s = s->next) {
        char why[256] = "";
        number++;
        status = run_step(s, &pool, &vars, why, sizeof why);
        if (status != PASSED) {
            snprintf(message, size, "step %d (%.32s): %s",
                     number, json_get(s, "action")->str, why);
            break;
        }
    }
    pool_free(&pool);
    return status;
}

static Result skipped(const Json *test_case, const char *why) {
    Result r = { json_get(test_case, "id")->str,
                 json_get(test_case, "name")->str, SKIPPED, 0, "" };
    snprintf(r.message, sizeof r.message, "%s", why);
    return r;
}

Result run_case(const Json *test_case) {
    const Json *skip = json_get(test_case, "skip");
    if (skip && skip->type == J_BOOL && skip->num) {
        return skipped(test_case, "marked skip");
    }
    const Json *raw = json_get(test_case, "retries");
    int retries = raw ? (int)raw->num : 0;
    Result r = skipped(test_case, "");
    do {
        r.attempts++;
        r.status = attempt(test_case, r.message, sizeof r.message);
    } while (r.status != PASSED && r.attempts <= retries);
    return r;
}

void run_suite(const Json *suite, int fail_fast, Result *results) {
    int stopped = 0, i = 0;
    for (const Json *c = json_get(suite, "cases")->child; c; c = c->next) {
        Result r = stopped ? skipped(c, "fail-fast") : run_case(c);
        if (fail_fast && (r.status == FAILED || r.status == ERRORED)) {
            stopped = 1;
        }
        results[i++] = r;
    }
}
