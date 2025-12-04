#include "userConsent.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <util/delay.h>

#define CONSENT_LED_PORT PORTD
#define CONSENT_LED_DDR  DDRD
#define CONSENT_LED_PIN  PD6

#define CONSENT_BTN_PORT PORTD
#define CONSENT_BTN_DDR  DDRD
#define CONSENT_BTN_PIN  PD2

static const uint8_t ramp[] = {
    0,16,32,48,64,80,96,112,128,144,160,176,192,208,224,240,
    224,208,192,176,160,144,128,112,96,80,64,48,32,16
};
static volatile uint8_t ramp_idx = 0;
static volatile uint8_t ramp_hold = 0;
static volatile uint16_t consent_ticks = 0;
static volatile bool consent_done = false;
static volatile bool consent_granted = false;

#define TIMEOUT_TICKS 10000  // environ 10s à 1 ms par overflow avec un prescaler de 64

/**
 * @brief Interruption de débordement du Timer0.
 * 
 * Cette ISR gère deux tâches :
 * 1. Met à jour le PWM de la LED pour créer un effet de dégradé (chaque pas dure environ 33ms)
 * 2. Vérifie l'état du bouton et le timeout pour déterminer si le consentement est accordé ou refusé
 * 
 * Chaque pas de rampe dure : 33 * overflow (environ 1ms) = environ 33.8ms
 * Durée totale d'un cycle : 30 valeurs * 33.8ms = environ 1 seconde
 */
ISR(TIMER0_OVF_vect) {
    // Partie gestion de la LED
    if (++ramp_hold >= 33) {
        ramp_hold = 0;
        OCR0A = ramp[ramp_idx++];
        if (ramp_idx >= sizeof(ramp)) {
            ramp_idx = 0;
        }
    }

    // Partie gestion du bouton et du timeout
    if (!consent_done) {
        // Bouton pressé (logique inversée car pull-up activée)
        if (!(PIND & (1 << CONSENT_BTN_PIN))) {
            consent_granted = true;
            consent_done = true;
        }
        // Timeout dépassé sans appui sur le bouton
        else if (++consent_ticks >= TIMEOUT_TICKS) {
            consent_granted = false;
            consent_done = true;
        }
    }
}

/**
 * @brief Démarre l'effet de pulsation de la LED et initialise le compteur de timeout.
 * 
 * Configure le Timer0 en mode Fast PWM sur OC0A (PD6) avec un prescaler de 64.
 * Réinitialise tous les compteurs et flags pour une nouvelle demande de consentement.
 */
static void led_pulse_start(void) {
    ramp_idx = 0;
    ramp_hold = 0;
    consent_ticks = 0;
    consent_done = false;
    consent_granted = false;

    TCCR0A = _BV(COM0A1) | _BV(WGM01) | _BV(WGM00); // Fast PWM, non-inversé sur OC0A
    TCCR0B = _BV(CS01) | _BV(CS00);                 // Prescaler 64
    TIMSK0 |= _BV(TOIE0);                           // Active l'interruption d'overflow
    OCR0A = 0;
}

/**
 * @brief Arrête l'effet de pulsation de la LED et désactive le Timer0.
 * 
 * Désactive l'interruption, arrête le timer et éteint la LED.
 */
static void led_pulse_stop(void) {
    TIMSK0 &= ~_BV(TOIE0);  // Désactive l'interruption
    TCCR0A = 0; // Arrête le PWM
    TCCR0B = 0; // Arrête le timer
    OCR0A = 0;
    CONSENT_LED_PORT &= ~(1 << CONSENT_LED_PIN);    // LED éteinte
}

/**
 * @brief Initialise le matériel pour la gestion du consentement utilisateur.
 * 
 * Configure la broche LED en sortie et la broche bouton en entrée avec pull-up interne.
 */
void user_consent_init(void) {
    CONSENT_LED_DDR |= (1 << CONSENT_LED_PIN);  // LED en sortie
    CONSENT_LED_PORT &= ~(1 << CONSENT_LED_PIN);    // LED éteinte au départ

    CONSENT_BTN_DDR &= ~(1 << CONSENT_BTN_PIN); // Bouton en entrée
    CONSENT_BTN_PORT |= (1 << CONSENT_BTN_PIN); // Active le pull-up interne
}

/**
 * @brief Demande le consentement de l'utilisateur.
 * 
 * Si AUTO_CONFIRMATION est défini, retourne immédiatement true.
 * Sinon, démarre la pulsation de la LED et attend que l'utilisateur appuie sur le bouton
 * ou que le timeout (10s) expire.
 * 
 * @return true si le consentement est accordé (bouton pressé), false si timeout expiré.
 */
bool user_consent_request(void) {
    if (AUTO_CONFIRMATION) {
        return true;
    }

    led_pulse_start();
    set_sleep_mode(SLEEP_MODE_IDLE);

    // Attente passive : on dort entre chaque interruption du Timer0
    while (!consent_done) {
        sleep_mode();
    }

    led_pulse_stop();

    // Attente du relâchement du bouton pour éviter les rebonds
    // et empêcher qu'un appui long soit interprété comme plusieurs appuis rapides
    // On fait une attente active
    if (consent_granted) {
        while (!(PIND & (1 << CONSENT_BTN_PIN))) {
            _delay_ms(10);
        }
    }

    return consent_granted;
}