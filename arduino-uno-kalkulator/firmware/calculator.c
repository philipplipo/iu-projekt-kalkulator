#include "calculator.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

static void spaces(const char **cursor) {
    while (**cursor == ' ') ++*cursor;
}

/* Validate the decimal grammar before conversion: strtod also accepts exponents. */
static const char *number(const char **cursor, float *value) {
    spaces(cursor);
    const char *start = *cursor;
    const char *end = start;
    if (*end == '+' || *end == '-') ++end;
    if (!isdigit((unsigned char)*end)) return "ERR SYNTAX";
    while (isdigit((unsigned char)*end)) ++end;
    if (*end == '.') {
        ++end;
        if (!isdigit((unsigned char)*end)) return "ERR SYNTAX";
        while (isdigit((unsigned char)*end)) ++end;
    }
    char *parsed;
    errno = 0;
    double raw = strtod(start, &parsed);
    if (parsed != end) return "ERR SYNTAX";
    if (errno == ERANGE || !isfinite(raw) || fabs(raw) > 1000000.0) return "ERR RANGE";
    *value = (float)raw;
    *cursor = end;
    return NULL;
}

static const char *calculate(float a, char op, float b, float *value) {
    switch (op) {
        case '+': *value = a + b; break;
        case '-': *value = a - b; break;
        case '*': *value = a * b; break;
        case '/':
            if (b == 0.0f) return "ERR DIV0";
            *value = a / b; break;
        default: return "ERR SYNTAX";
    }
    return isfinite(*value) && fabsf(*value) <= 1000000.0f ? NULL : "ERR RANGE";
}

void evaluate(const char *line, char reply[REPLY_SIZE]) {
    float a, b, value;
    char op = 0;
    const char *error = number(&line, &a);
    if (!error) {
        spaces(&line);
        if (*line && strchr("+-*/", *line)) op = *line++;
        else error = "ERR SYNTAX";
    }
    if (!error) error = number(&line, &b);
    spaces(&line);
    if (!error && *line) error = "ERR SYNTAX";
    if (!error) error = calculate(a, op, b, &value);
    if (error) {
        strcpy(reply, error);
        return;
    }
    snprintf(reply, REPLY_SIZE, "OK %.6f", (double)value);
    char *end = reply + strlen(reply);
    while (end > reply && end[-1] == '0') --end;
    if (end[-1] == '.') --end;
    *end = 0;
    if (strcmp(reply, "OK -0") == 0) strcpy(reply, "OK 0");
}

int receive_byte(Receiver *rx, unsigned char byte, char reply[REPLY_SIZE]) {
    if (byte == '\n') {
        rx->text[rx->length] = 0;
        if (rx->too_long) strcpy(reply, "ERR LEN");
        else if (rx->invalid) strcpy(reply, "ERR SYNTAX");
        else evaluate(rx->text, reply);
        *rx = (Receiver){0};
        return 1;
    }
    /* A CR is valid only immediately before LF. Even after an error, consume
       the rest of the line so its tail cannot become a second request. */
    if (rx->cr) rx->invalid = 1;
    if (byte == '\r') { rx->cr = 1; return 0; }
    if (rx->length == MAX_LINE) rx->too_long = 1;
    else {
        if (byte < 32 || byte > 126) rx->invalid = 1;
        rx->text[rx->length++] = (char)byte;
    }
    return 0;
}
