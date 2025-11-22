#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define BAUD 115200
#define MY_UBRR (F_CPU/16/BAUD-1)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <stdint.h>
#include <util/delay.h>
#include <avr/eeprom.h>

void UART_init(void);
char UART__getc(void);
void UART__putc(char data);

//En EEPROM on a 1024 * 8

uint8_t EEMEM eepromData[2] = {0, 5}; // 2 espaces en EEPROM
uint8_t currentIndex = 0; // Index courant (0 ou 1)

void UART_init(void) {
    /* Force normal speed (U2X0 = 0) and clear other flags we don't use */
    UCSR0A = 0;

    /* Set baud rate */
    UBRR0H = (uint8_t)( (MY_UBRR >> 8) & 0x0F );
    UBRR0L = (uint8_t)( MY_UBRR & 0xFF );

    /* 8 data bits, no parity, 1 stop bit => UCSZ01=1, UCSZ00=1, UMSEL0=0 (default) */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);

    /* Ensure UCSZ02 = 0 (in UCSR0B) and enable RX/TX */
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
}

char UART__getc(void) {
    // Attendre que des données soient reçues
    while (!(UCSR0A & (1 << RXC0)));
    // Lire et retourner le caractère reçu
    return UDR0;
}


void UART__putc(char data) {
    // Attendre que le registre de transmission soit prêt
    while (!(UCSR0A & (1 << UDRE0)));
    // Envoyer le caractère
    UDR0 = data;
}


int main(void) {
    UART_init(); // Initialiser l'USART0

    for (;;) {
        char received_char = UART__getc(); // Lire un caractère reçu
        if(received_char == 'r'){
            // Sélectionner l'espace 0
            currentIndex = 0;
        }
        else if(received_char == 'w'){
            // Sélectionner l'espace 1
            currentIndex = 1;
        }
        else if (received_char == 'z') {
            // Lire la valeur stockée en EEPROM à l'index courant
            uint8_t value = eeprom_read_byte(&eepromData[currentIndex]);
            // Envoyer la valeur lue via UART
            UART__putc(value);
        }
        else{
            // Écrire à l'index courant
            eeprom_write_byte(&eepromData[currentIndex], received_char);
            UART__putc(received_char);   
        }
    }

    return 0;
}