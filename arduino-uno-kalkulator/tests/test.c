#include "../firmware/calculator.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    const struct { const char *input; const char *expected; } cases[] = {
        {"34 * 72\n","OK 2448"}, {"3.5 * 2\r\n","OK 7"}, {"-3.5 * -2\n","OK 7"},
        {"2 + 3\n","OK 5"}, {"2 - 3\n","OK -1"}, {"1 / 4\n","OK 0.25"},
        {"1/3\n","OK 0.333333"}, {"12 / 0\n","ERR DIV0"}, {"2 + 3x\n","ERR SYNTAX"},
        {"1,5 + 2\n","ERR SYNTAX"}, {"1000000+1\n","ERR RANGE"},
        {"1000001-1\n","ERR RANGE"}, {"2+\n","ERR SYNTAX"}, {"\n","ERR SYNTAX"},
        {"2\r+3\n","ERR SYNTAX"}, {"1e2 + 3\n","ERR SYNTAX"}, {"-0/2\n","OK 0"},
        {"1. + 2\n","ERR SYNTAX"}, {"0.5 * 4\n","OK 2"},
        {"                                                               1\n","ERR LEN"},
        {"1+1\n","OK 2"}
    };
    /* Reuse the receiver across cases to test recovery after a rejected line. */
    Receiver rx = {0};
    char reply[REPLY_SIZE];
    int failures = 0;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        int count = 0;
        for (const char *p = cases[i].input; *p; ++p) {
            if (receive_byte(&rx, (unsigned char)*p, reply)) {
                ++count;
                if (*p != '\n' || strcmp(reply, cases[i].expected)) ++failures;
            }
        }
        if (count != 1) ++failures;
        printf("%02zu  %s\n", i+1, reply);
    }
    printf("Failures: %d\n", failures);
    return failures != 0;
}
