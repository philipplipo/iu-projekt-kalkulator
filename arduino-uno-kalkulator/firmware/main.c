#include <avr/io.h>
#include "calculator.h"
#define BAUD_RATE 9600UL

static void send_line(const char *text) {
    while (*text) {
        while (!(UCSR0A & _BV(UDRE0))) {}
        UDR0 = *text++;
    }
    while (!(UCSR0A & _BV(UDRE0))) {}
    UDR0 = '\n';
}

int main(void) {
    /* Normal USART speed uses a clock divider of 16. The frame is 8N1. */
    UBRR0 = F_CPU / (16UL * BAUD_RATE) - 1;
    UCSR0A = 0;
    UCSR0B = _BV(RXEN0) | _BV(TXEN0);
    UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
    Receiver receiver = {0};
    char reply[REPLY_SIZE];
    for (;;) {
        while (!(UCSR0A & _BV(RXC0))) {}
        /* Read the error flags before UDR0 advances the receive buffer. */
        unsigned char status = UCSR0A;
        unsigned char byte = UDR0;
        if (status & (_BV(FE0) | _BV(DOR0) | _BV(UPE0))) receiver.invalid = 1;
        if (receive_byte(&receiver, byte, reply)) send_line(reply);
    }
}
