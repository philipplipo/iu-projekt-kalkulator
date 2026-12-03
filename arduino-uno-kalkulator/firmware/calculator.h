#ifndef CALCULATOR_H
#define CALCULATOR_H
#include <stddef.h>
#define MAX_LINE 63
#define REPLY_SIZE 64
typedef struct {
    char text[MAX_LINE + 1];
    size_t length;
    int invalid;
    int too_long;
    int cr;
} Receiver;
/* Start with a zeroed Receiver and keep it between bytes. LF completes a
   request, writes a reply without its line ending, and resets the receiver.
   Returns 1 for a complete reply (including errors), otherwise 0. */
int receive_byte(Receiver *rx, unsigned char byte, char reply[REPLY_SIZE]);
void evaluate(const char *line, char reply[REPLY_SIZE]);
#endif
