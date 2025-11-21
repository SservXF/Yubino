#include <avr/interrupt.h>
#include "uart_buffer.h"
#include "utils.h"

int main(void) {
    uart_buffer_init();
    //utils_init();
    sei();

    for (;;) {
        struct RequestTrame* trame = read_trame();
        if (trame) {
            uart_buffer_write_byte('0');
            free_trame(trame);
        } else {
            uart_buffer_write_byte('1');
        }
    }
}