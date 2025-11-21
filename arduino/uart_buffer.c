#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define BAUD 115200
#define MY_UBRR (F_CPU/16/BAUD-1)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include "uart_buffer.h"

struct ring_buffer {
    uint8_t* buffer;
    uint8_t head;
    uint8_t tail;
    uint8_t maxlen;
};

static void ring_buffer_init(struct ring_buffer* rb, uint8_t* buffer, uint8_t buffer_size) {
    rb->buffer = buffer;
    rb->maxlen = buffer_size;
    rb->head = 0;
    rb->tail = 0;
}

static void ring_buffer_push(struct ring_buffer* rb, uint8_t data) {
    uint8_t next = rb->head + 1;
    if (next >= rb->maxlen) next = 0;
    rb->buffer[rb->head] = data;
    rb->head = next;
    if (rb->head == rb->tail) {
        uint8_t t = rb->tail + 1;
        if (t >= rb->maxlen) t = 0;
        rb->tail = t;
    }
}

static uint8_t ring_buffer_pop(struct ring_buffer* rb, uint8_t* data) {
    uint8_t sreg = SREG;
    cli();
    if (rb->head == rb->tail) {
        SREG = sreg;
        return 0;
    }
    *data = rb->buffer[rb->tail];
    rb->tail++;
    if (rb->tail >= rb->maxlen) rb->tail = 0;
    SREG = sreg;
    return 1;
}

#define RX_BUF_SIZE 64
static uint8_t rx_buf_array[RX_BUF_SIZE];
static struct ring_buffer rx_rb;

void uart_buffer_init(void) {
    ring_buffer_init(&rx_rb, rx_buf_array, RX_BUF_SIZE);

    UCSR0A = 0;
    UBRR0H = (uint8_t)((MY_UBRR >> 8) & 0x0F);
    UBRR0L = (uint8_t)(MY_UBRR & 0xFF);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);
}

uint8_t uart_buffer_available(void) {
    uint8_t sreg = SREG;
    cli();
    uint8_t head = rx_rb.head;
    uint8_t tail = rx_rb.tail;
    uint8_t maxlen = rx_rb.maxlen;
    SREG = sreg;
    if (head >= tail) {
        return head - tail;
    }
    return (uint8_t)(maxlen - tail + head);
}

uint8_t uart_buffer_try_read(uint8_t* data) {
    return ring_buffer_pop(&rx_rb, data);
}

void uart_buffer_read_byte(uint8_t* data) {
    while (!uart_buffer_try_read(data)) {
        /* Attente active */
    }
}

void uart_buffer_read(uint8_t* buffer, uint16_t length) {
    for (uint16_t i = 0; i < length; ++i) {
        uart_buffer_read_byte(&buffer[i]);
    }
}

void uart_buffer_write_byte(uint8_t data) {
    while (!(UCSR0A & (1 << UDRE0))) {
        /* Attente que le registre soit prêt */
    }
    UDR0 = data;
}

void uart_buffer_write(const uint8_t* data, uint16_t length) {
    for (uint16_t i = 0; i < length; ++i) {
        uart_buffer_write_byte(data[i]);
    }
}

ISR(USART_RX_vect) {
    uint8_t c = UDR0;
    ring_buffer_push(&rx_rb, c);
}