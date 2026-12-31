#ifndef JSON_H
#define JSON_H
#include <stddef.h>

typedef enum { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ } JsonType;

typedef struct Json {
    JsonType type;
    double num;           /* number, or 0/1 for booleans */
    char *str;            /* string value */
    char *key;            /* member name inside an object */
    struct Json *child;   /* first item of an array or object */
    struct Json *next;    /* next sibling */
    struct Json *all;     /* allocation list, used for freeing */
} Json;

/* Every node belongs to a pool and is freed with the pool. */
typedef struct { Json *head; } Pool;

Json *json_new(Pool *pool, JsonType type);
Json *json_string(Pool *pool, const char *text);
Json *json_parse(Pool *pool, const char *text);   /* NULL if invalid */
const Json *json_get(const Json *object, const char *key);
const Json *json_at(const Json *array, int index);
int json_equal(const Json *a, const Json *b);
void json_text(const Json *value, char *out, size_t size);
void pool_free(Pool *pool);
char *copy_string(const char *text, size_t length);

#endif
