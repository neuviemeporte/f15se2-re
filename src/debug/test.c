/* test.c - tries out the log functions */
#include <stdio.h>

#include "log.h"

void testTrace() {
    int a = 1, b = 2, c = 3;
    printf("Testing log functions: ");
    Log(("Foobar a = %d, b = %d, c = %d", a, b, c));
    LogError(("Foobar a = %d, b = %d, c = %d", a, b, c));
    printf("OK\n");
}

int main() {
    log_set_app("test");
    printf("Running F15 SE2 unit test application\n");
    testTrace();
    printf("All tests passed\n");
    return 0;
}