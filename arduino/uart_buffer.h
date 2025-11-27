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


/**
 * @brief Initialise le buffer UART.
 */
void uart_buffer_init(void);

/** 
 * @brief Retourne le nombre d'octets disponibles dans le buffer de réception.
 * 
 * @return Le nombre d'octets disponibles à lire.
 */
uint8_t uart_buffer_available(void);


/**
 * @brief Tente de lire un octet depuis le buffer UART.
 * 
 * @param data Pointeur vers la variable où stocker l'octet lu.
 * @return 1 si un octet a été lu, 0 sinon.
 */
uint8_t uart_buffer_try_read(uint8_t* data);

/**
 * @brief Lit un octet depuis le buffer UART, en attente active
 * 
 * @param data Pointeur vers la variable où stocker l'octet lu.
 */
void uart_buffer_read_byte(uint8_t* data);

/**
 * @brief Lit un nombre exact d'octets depuis le buffer UART, en attente active
 * 
 * @param buffer Pointeur vers le buffer où stocker les octets lus.
 * @param length Nombre d'octets à lire.
 */
void uart_buffer_read(uint8_t* buffer, uint16_t length);

/**
 * @brief Écrit un octet dans le buffer UART.
 * 
 * @param data Octet à écrire.
 */
void uart_buffer_write_byte(uint8_t data);

/**
 * @brief Écrit un nombre exact d'octets dans le buffer UART.
 * 
 * @param data Pointeur vers le buffer contenant les octets à écrire.
 * @param length Nombre d'octets à écrire.
 */
void uart_buffer_write(const uint8_t* data, uint16_t length);

#endif