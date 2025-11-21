#ifndef UART_BUFFER_H
#define UART_BUFFER_H

#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define BAUD 115200
#define MY_UBRR ((F_CPU / (8UL * BAUD)) - 1)

void uart_buffer_init(void);
uint8_t uart_buffer_available(void);
uint8_t uart_buffer_try_read(uint8_t* data);
void uart_buffer_read_byte(uint8_t* data);
void uart_buffer_read(uint8_t* buffer, uint16_t length);
void uart_buffer_write_byte(uint8_t data);
void uart_buffer_write(const uint8_t* data, uint16_t length);

#endif