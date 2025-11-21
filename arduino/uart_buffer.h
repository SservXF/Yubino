#ifndef UART_BUFFER_H
#define UART_BUFFER_H

#include <stdint.h>

void uart_buffer_init(void);
uint8_t uart_buffer_available(void);
uint8_t uart_buffer_try_read(uint8_t* data);
void uart_buffer_read_byte(uint8_t* data);
void uart_buffer_read(uint8_t* buffer, uint16_t length);
void uart_buffer_write_byte(uint8_t data);
void uart_buffer_write(const uint8_t* data, uint16_t length);

#endif