#include "uart_buffer.h"

/**
 * @brief Structure de buffer circulaire pour la gestion de l'UART.
 */
struct ring_buffer {
    uint8_t* buffer;
    uint8_t head;
    uint8_t tail;
    uint8_t maxlen;
};

/**
 * @brief Initialise le buffer UART.
 * @param rb Pointeur vers le buffer circulaire.
 * @param buffer Pointeur vers le tableau d'octets utilisé comme buffer.
 * @param buffer_size Taille du buffer.
 */
static void ring_buffer_init(struct ring_buffer* rb, uint8_t* buffer, uint8_t buffer_size) {
    rb->buffer = buffer;
    rb->maxlen = buffer_size;
    rb->head = 0;
    rb->tail = 0;
}

/**
 * @brief Ajoute un octet au buffer circulaire.
 * 
 * @param rb Pointeur vers le buffer circulaire.
 * @param data Octet à ajouter.
 */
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

/**
 * @brief Retire un octet du buffer circulaire.
 * 
 * @param rb Pointeur vers le buffer circulaire.
 * @param data Pointeur vers la variable où stocker l'octet retiré.
 * @return 1 si un octet a été retiré, 0 si le buffer est vide.
 */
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

/**
 * @brief Taille du buffer de réception UART.
 */
#define RX_BUF_SIZE 64
/**
 * @brief Buffer de réception UART et structure de gestion.
 */
static uint8_t rx_buf_array[RX_BUF_SIZE];

/**
 * @brief Structure de gestion du buffer de réception UART.
 */
static struct ring_buffer rx_rb;

/**
 * @brief Initialise le buffer UART.
 */
void uart_buffer_init(void) {
    ring_buffer_init(&rx_rb, rx_buf_array, RX_BUF_SIZE);

    UCSR0A = (1 << U2X0);
    UBRR0H = (uint8_t)((MY_UBRR >> 8) & 0x0F);
    UBRR0L = (uint8_t)(MY_UBRR & 0xFF);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);
}

/** 
 * @brief Retourne le nombre d'octets disponibles dans le buffer de réception.
 * 
 * @return Le nombre d'octets disponibles à lire.
 */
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

/**
 * @brief Tente de lire un octet depuis le buffer UART.
 * 
 * @param data Pointeur vers la variable où stocker l'octet lu.
 * @return 1 si un octet a été lu, 0 sinon.
 */
uint8_t uart_buffer_try_read(uint8_t* data) {
    return ring_buffer_pop(&rx_rb, data);
}

/**
 * @brief Lit un octet depuis le buffer UART, en attente active
 * 
 * @param data Pointeur vers la variable où stocker l'octet lu.
 */
void uart_buffer_read_byte(uint8_t* data) {
    while (!uart_buffer_try_read(data)) {
        /* Attente active */
    }
}

/**
 * @brief Lit un nombre exact d'octets depuis le buffer UART, en attente active
 * 
 * @param buffer Pointeur vers le buffer où stocker les octets lus.
 * @param length Nombre d'octets à lire.
 */
void uart_buffer_read(uint8_t* buffer, uint16_t length) {
    for (uint16_t i = 0; i < length; ++i) {
        uart_buffer_read_byte(&buffer[i]);
    }
}

/**
 * @brief Écrit un octet dans le buffer UART.
 * 
 * @param data Octet à écrire.
 */
void uart_buffer_write_byte(uint8_t data) {
    while (!(UCSR0A & (1 << UDRE0))) {
        /* Attente que le registre soit prêt */
    }
    UDR0 = data;
}

/**
 * @brief Écrit un nombre exact d'octets dans le buffer UART.
 * 
 * @param data Pointeur vers le buffer contenant les octets à écrire.
 * @param length Nombre d'octets à écrire.
 */
void uart_buffer_write(const uint8_t* data, uint16_t length) {
    for (uint16_t i = 0; i < length; ++i) {
        uart_buffer_write_byte(data[i]);
    }
}

/**
 * @brief Gestionnaire d'interruption pour la réception UART.
 * 
 * Cette fonction est appelée automatiquement lorsque des données sont reçues via l'UART.
 * Elle lit l'octet reçu et l'ajoute au buffer circulaire de réception.
 */
ISR(USART_RX_vect) {
    uint8_t c = UDR0;
    ring_buffer_push(&rx_rb, c);
}