#include "RNG.h"

static bool entropy_ready = false;

/**
 * @brief Initialise l’ADC et le timer pour disposer de sources d’entropie matérielle.
 * 
 * Le Timer0 s'incrémente continuellement (TCNT0++).
 * Entre deux lectures ADC, le timer aura avancé d'un nombre de ticks variable car les conversions ADC prennent un temps légèrement fluctuant.
 * Ce jitter temporel ajoute de l'imprévisibilité.
 */
static void entropy_sources_init(void) {
    /* Active l'alimentation de l'ADC (Power Reduction Register) */
    PRR &= ~(1 << PRADC);
    /**
     * REFS0 = utilise AVcc (5V) comme référence de tension
     * ADLAR = aligne le résultat à gauche (on lira ADCH pour avoir les 8 bits de poids fort)
     */
    ADMUX = (1 << REFS0) | (1 << ADLAR);
    /**
     * ADEN = Active l'ADC
     * ADPS2:0 = Prescaler 128 (ralentit l'horloge ADC pour plus de précision)
     */
    ADCSRA = (1 << ADEN) |
             (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
    
    /* Mode de déclenchement libre (pas d'auto-trigger) */
    ADCSRB = 0;

    TCCR0A = 0;
    /* Lance Timer0 avec prescaler /8 */
    TCCR0B = (1 << CS01);
}

/**
 * @brief Assure que les sources d’entropie sont initialisées.
 */
static void ensure_entropy_ready(void) {
    if (entropy_ready) {
        return;
    }
    entropy_sources_init();
    entropy_ready = true;
}

/**
 * @brief Lance une conversion ADC sur une entrée flottante et combine les deux octets pour extraire du bruit.
 * Ce qu'il se passe réellement :
 * - L'ADC mesure une tension aléatoire (disons 2,347 V un coup, 2,351 V le suivant).
 * - Le résultat est un nombre 10 bits (de 0 à 1023). On récupère les 8 bits bas (ADCL) et les 2 bits hauts + padding (ADCH).
 * - On fait un XOR entre low et high pour mélanger les variations et obtenir un octet "randomisé".
 */
static uint8_t adc_noise_sample(void) {
    /* Démarre une conversion ADC */
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) {
        /* Attente active : tant que le bit ADSC est à 1, la conversion est en cours */
    }
    /* Lit l'octet de poids faible du résultat (10 bits au total) */
    uint8_t low = ADCL;
    /* Lit l'octet de poids fort */
    uint8_t high = ADCH;

    /* XOR des deux octets pour mélanger les bits */
    return low ^ high;
}

/**
 * @brief Accumule 8 bits en mélangeant bruit ADC et jitter du timer afin de produire un octet aléatoire.
 */
static uint8_t collect_random_byte(void) {
    uint8_t byte = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        /* Décale le résultat d'un bit vers la gauche */
        byte <<= 1;
        /* Combine le bruit ADC avec la valeur actuelle du Timer0 */
        uint8_t noise = adc_noise_sample() ^ TCNT0;
        /* Et on garde uniquement le bit de poids faible */
        byte |= (noise & 0x01);
    }
    return byte;
}

/**
 * @brief Implémentation du callback RNG attendu par uECC : remplit le tampon demandé en octets aléatoires.
 */
static int avr_uECC_rng(uint8_t* dest, unsigned size) {
    ensure_entropy_ready();
    for (unsigned i = 0; i < size; ++i) {
        dest[i] = collect_random_byte();
    }
    return 1;
}

/**
 * @brief Remplit le tampon spécifié avec des octets aléatoires.
 */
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

/**
 * @brief Initialise la fonction de génération de nombres aléatoires pour la bibliothèque uECC.
 * Cette fonction doit être appelée avant toute opération cryptographique utilisant uECC.
 * 
 * On mettra à jour cette fonction via uECC_set_rng(uECC_RNG_Function rng_function);
 * 
 * On utilisera des périphériques comme l’ADC et un timer pour collecter de l’entropie.
 */
void init_uECC_rng_function(void) {
    ensure_entropy_ready();
    uECC_set_rng(avr_uECC_rng);
}