#include "RNG.h"

static bool entropy_ready = false;

/**
 * Initialise l’ADC et le timer pour disposer de sources d’entropie matérielle.
 */
static void entropy_sources_init(void) {
    PRR &= ~(1 << PRADC);                   // ensure ADC clocked
    ADMUX = (1 << REFS0) | (1 << ADLAR);    // AVcc ref, left-adjust, ADC0 floating
    ADCSRA = (1 << ADEN) |                  // enable ADC
             (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); // prescaler 128
    ADCSRB = 0;

    TCCR0A = 0;
    TCCR0B = (1 << CS01);                   // Timer0 running at F_CPU/8
}

static void ensure_entropy_ready(void) {
    if (entropy_ready) {
        return;
    }
    entropy_sources_init();
    entropy_ready = true;
}

/**
 * Lance une conversion ADC sur une entrée flottante et combine les deux octets pour extraire du bruit.
 */
static uint8_t adc_noise_sample(void) {
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) {
        // wait
    }
    uint8_t low = ADCL;
    uint8_t high = ADCH;
    return low ^ high;
}

/**
 * Accumule 8 bits en mélangeant bruit ADC et jitter du timer afin de produire un octet aléatoire.
 */
static uint8_t collect_random_byte(void) {
    uint8_t byte = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        byte <<= 1;
        uint8_t noise = adc_noise_sample() ^ TCNT0;
        byte |= (noise & 0x01);
    }
    return byte;
}

/**
 * Implémentation du callback RNG attendu par uECC : remplit le tampon demandé en octets aléatoires.
 */
static int avr_uECC_rng(uint8_t* dest, unsigned size) {
    ensure_entropy_ready();
    for (unsigned i = 0; i < size; ++i) {
        dest[i] = collect_random_byte();
    }
    return 1;
}

bool rng_get_bytes(uint8_t* buffer, size_t length) {
    if (!buffer || length == 0) {
        return false;
    }
    ensure_entropy_ready();
    for (size_t i = 0; i < length; ++i) {
        buffer[i] = collect_random_byte();
    }
    return true;
}

void init_uECC_rng_function(void) {
    ensure_entropy_ready();
    uECC_set_rng(avr_uECC_rng);
}