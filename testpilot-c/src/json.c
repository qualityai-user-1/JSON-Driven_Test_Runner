#include "json.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DEPTH 100

typedef struct {
    Pool *pool;
    const char *p;
} Parser;

static Json *parse_value(Parser *ps, int depth);

static void *allocate(size_t size) {
    void *memory = calloc(1, size);
    if (!memory) {
        fputs("Out of memory\n", stderr);
        exit(2);
    }
    return memory;
}

char *copy_string(const char *text, size_t length) {
    char *copy = allocate(length + 1);
    memcpy(copy, text, length);
    return copy;
}

Json *json_new(Pool *pool, JsonType type) {
    Json *node = allocate(sizeof *node);
    node->type = type;
    node->all = pool->head;
    pool->head = node;
    return node;
}

Json *json_string(Pool *pool, const char *text) {
    Json *node = json_new(pool, J_STR);
    node->str = copy_string(text, strlen(text));
    return node;
}

void pool_free(Pool *pool) {
    Json *node = pool->head;
    while (node) {
        Json *next = node->all;
        free(node->str);
        free(node->key);
        free(node);
        node = next;
    }
    pool->head = NULL;
}

static void skip_space(Parser *ps) {
    while (isspace((unsigned char)*ps->p)) ps->p++;
}

static int take(Parser *ps, char expected) {
    skip_space(ps);
    if (*ps->p != expected) return 0;
    ps->p++;
    return 1;
}

/* Reads the rest of a string after the opening quote. */
static char *parse_string(Parser *ps) {
    char *out = allocate(strlen(ps->p) + 1);
    size_t n = 0;
    while (*ps->p && *ps->p != '"') {
        char c = *ps->p++;
        if (c == '\\') {
            c = *ps->p;
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
            else if (c != '"' && c != '\\' && c != '/') goto fail;
            ps->p++;
        }
        out[n++] = c;
    }
    if (*ps->p != '"') goto fail;
    ps->p++;
    return out;
fail:
    free(out);
    return NULL;
}

static Json *parse_container(Parser *ps, JsonType type, int depth) {
    char close = type == J_OBJ ? '}' : ']';
    Json *node = json_new(ps->pool, type);
    Json **tail = &node->child;
    if (take(ps, close)) return node;
    do {
        char *key = NULL;
        if (type == J_OBJ) {
            if (!take(ps, '"') || !(key = parse_string(ps))) return NULL;
            if (!take(ps, ':')) {
                free(key);
                return NULL;
            }
        }
        Json *item = parse_value(ps, depth + 1);
        if (!item) {
            free(key);
            return NULL;
        }
        item->key = key;
        *tail = item;
        tail = &item->next;
    } while (take(ps, ','));
    return take(ps, close) ? node : NULL;
}

static Json *parse_literal(Parser *ps, const char *word,
                           JsonType type, double num) {
    size_t length = strlen(word);
    if (strncmp(ps->p, word, length) != 0) return NULL;
    ps->p += length;
    Json *node = json_new(ps->pool, type);
    node->num = num;
    return node;
}

static Json *parse_value(Parser *ps, int depth) {
    if (depth > MAX_DEPTH) return NULL;
    if (take(ps, '{')) return parse_container(ps, J_OBJ, depth);
    if (take(ps, '[')) return parse_container(ps, J_ARR, depth);
    if (take(ps, '"')) {
        char *text = parse_string(ps);
        if (!text) return NULL;
        Json *node = json_new(ps->pool, J_STR);
        node->str = text;
        return node;
    }
    if (*ps->p == 't') return parse_literal(ps, "true", J_BOOL, 1);
    if (*ps->p == 'f') return parse_literal(ps, "false", J_BOOL, 0);
    if (*ps->p == 'n') return parse_literal(ps, "null", J_NULL, 0);

    char *end;
    double value = strtod(ps->p, &end);
    if (end == ps->p) return NULL;
    ps->p = end;
    Json *node = json_new(ps->pool, J_NUM);
    node->num = value;
    return node;
}

Json *json_parse(Pool *pool, const char *text) {
    Parser ps = { pool, text };
    Json *root = parse_value(&ps, 0);
    skip_space(&ps);
    return *ps.p ? NULL : root;
}

const Json *json_get(const Json *object, const char *key) {
    if (!object || object->type != J_OBJ) return NULL;
    for (const Json *c = object->child; c; c = c->next) {
        if (strcmp(c->key, key) == 0) return c;
    }
    return NULL;
}

const Json *json_at(const Json *array, int index) {
    if (!array || array->type != J_ARR) return NULL;
    const Json *c = array->child;
    while (c && index-- > 0) c = c->next;
    return c;
}

int json_equal(const Json *a, const Json *b) {
    if (!a || !b || a->type != b->type) return 0;
    if (a->type == J_STR) return strcmp(a->str, b->str) == 0;
    if (a->type == J_NUM || a->type == J_BOOL) return a->num == b->num;
    const Json *x = a->child, *y = b->child;
    for (; x && y; x = x->next, y = y->next) {
        if (a->type == J_OBJ && strcmp(x->key, y->key) != 0) return 0;
        if (!json_equal(x, y)) return 0;
    }
    return !x && !y;
}

void json_text(const Json *value, char *out, size_t size) {
    if (value->type == J_STR) snprintf(out, size, "%s", value->str);
    else if (value->type == J_NUM) snprintf(out, size, "%g", value->num);
    else if (value->type == J_BOOL) {
        snprintf(out, size, "%s", value->num ? "true" : "false");
    } else if (value->type == J_NULL) snprintf(out, size, "null");
    else snprintf(out, size, value->type == J_ARR ? "[...]" : "{...}");
}
