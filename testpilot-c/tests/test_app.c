#include <assert.h>
#include <string.h>

#include "../src/report.h"

static void check_case(const char *steps, Status expected) {
    char text[512];
    Pool pool = { NULL };
    snprintf(text, sizeof text,
             "{\"id\":\"T\",\"name\":\"T\",\"steps\":%s}", steps);
    Json *test_case = json_parse(&pool, text);
    assert(test_case);
    assert(run_case(test_case).status == expected);
    pool_free(&pool);
}

int main(void) {
    check_case("[{\"action\":\"set\",\"args\":[1]}]", PASSED);
    check_case("[{\"action\":\"assert_equal\",\"args\":[1,2]}]", FAILED);
    check_case("[{\"action\":\"nope\"}]", ERRORED);
    check_case("[{\"action\":\"set\",\"args\":[\"$x\"]}]", ERRORED);
    check_case("[{\"action\":\"divide\",\"args\":[1,0]}]", ERRORED);

    Pool pool = { NULL };
    assert(json_parse(&pool, "{\"a\":") == NULL);
    Json *suite = json_parse(&pool,
        "{\"cases\":[{\"id\":\"A\",\"name\":\"a\","
        "\"steps\":[{\"action\":\"nope\"}]},"
        "{\"id\":\"B\",\"name\":\"b\",\"steps\":[{\"action\":\"set\"}]}]}");
    assert(validate_suite(suite) == NULL);
    Result results[2];
    run_suite(suite, 1, results);
    assert(results[1].status == SKIPPED);
    pool_free(&pool);
    puts("All tests passed");
    return 0;
}
