#include "actions.h"

#include <stdio.h>
#include <string.h>

typedef Status (*ActionFn)(Call *call, Json **out);

static Status error(Call *call, const char *why) {
    snprintf(call->message, sizeof call->message, "%s", why);
    return ERRORED;
}

static int numbers(const Call *call) {
    for (int i = 0; i < call->argc; i++) {
        if (call->args[i]->type != J_NUM) return 0;
    }
    return 1;
}

static Status number_result(Call *call, double value, Json **out) {
    *out = json_new(call->pool, J_NUM);
    (*out)->num = value;
    return PASSED;
}

static Status act_set(Call *call, Json **out) {
    if (call->argc != 1) return error(call, "set needs 1 argument");
    *out = call->args[0];
    return PASSED;
}

static Status act_add(Call *call, Json **out) {
    if (!numbers(call)) return error(call, "add needs numbers");
    double total = 0;
    for (int i = 0; i < call->argc; i++) total += call->args[i]->num;
    return number_result(call, total, out);
}

static Status act_multiply(Call *call, Json **out) {
    if (!numbers(call)) return error(call, "multiply needs numbers");
    double total = 1;
    for (int i = 0; i < call->argc; i++) total *= call->args[i]->num;
    return number_result(call, total, out);
}

static Status act_divide(Call *call, Json **out) {
    if (call->argc != 2 || !numbers(call)) {
        return error(call, "divide needs 2 numbers");
    }
    if (call->args[1]->num == 0) return error(call, "division by zero");
    return number_result(call,
                         call->args[0]->num / call->args[1]->num, out);
}

static Status act_concat(Call *call, Json **out) {
    char joined[1024] = "";
    for (int i = 0; i < call->argc; i++) {
        size_t used = strlen(joined);
        json_text(call->args[i], joined + used, sizeof joined - used);
    }
    *out = json_string(call->pool, joined);
    return PASSED;
}

static Status act_get(Call *call, Json **out) {
    if (call->argc != 2 || call->args[1]->type != J_STR) {
        return error(call, "get needs an object and a key");
    }
    const Json *found = json_get(call->args[0], call->args[1]->str);
    if (!found) return error(call, "missing key");
    *out = (Json *)found;
    return PASSED;
}

static Status verdict(Call *call, int ok, const char *relation, Json **out) {
    char left[64], right[64];
    if (ok) {
        *out = json_new(call->pool, J_BOOL);
        (*out)->num = 1;
        return PASSED;
    }
    json_text(call->args[0], left, sizeof left);
    json_text(call->args[1], right, sizeof right);
    snprintf(call->message, sizeof call->message,
             "%s %s %s", left, relation, right);
    return FAILED;
}

static Status act_equal(Call *call, Json **out) {
    if (call->argc != 2) return error(call, "needs 2 arguments");
    return verdict(call, json_equal(call->args[0], call->args[1]),
                   "does not equal", out);
}

static Status act_contains(Call *call, Json **out) {
    if (call->argc != 2 || call->args[0]->type != J_STR
            || call->args[1]->type != J_STR) {
        return error(call, "assert_contains needs 2 strings");
    }
    int ok = strstr(call->args[0]->str, call->args[1]->str) != NULL;
    return verdict(call, ok, "does not contain", out);
}

static Status act_less(Call *call, Json **out) {
    if (call->argc != 2 || !numbers(call)) {
        return error(call, "assert_less needs 2 numbers");
    }
    return verdict(call, call->args[0]->num < call->args[1]->num,
                   "is not less than", out);
}

static const struct { const char *name; ActionFn fn; } ACTIONS[] = {
    { "set", act_set },
    { "add", act_add },
    { "multiply", act_multiply },
    { "divide", act_divide },
    { "concat", act_concat },
    { "get", act_get },
    { "assert_equal", act_equal },
    { "assert_contains", act_contains },
    { "assert_less", act_less },
};

Status run_action(const char *name, Call *call, Json **out) {
    for (size_t i = 0; i < sizeof ACTIONS / sizeof ACTIONS[0]; i++) {
        if (strcmp(ACTIONS[i].name, name) == 0) {
            return ACTIONS[i].fn(call, out);
        }
    }
    return error(call, "unknown action");
}
