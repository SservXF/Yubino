#include "userConsent.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#define CONSENT_LED_PORT PORTD
#define CONSENT_LED_DDR  DDRD
#define CONSENT_LED_PIN  PD6

#define CONSENT_BTN_PORT PORTD
#define CONSENT_BTN_DDR  DDRD
#define CONSENT_BTN_PIN  PD2

/**
 * @brief Tableau de valeurs pour la rampe de luminosité de la LED.
 */
static const uint8_t ramp[] = {
    0,16,32,48,64,80,96,112,128,144,160,176,192,208,224,240,
    224,208,192,176,160,144,128,112,96,80,64,48,32,16
};
static volatile uint8_t ramp_idx = 0;
static volatile uint8_t ramp_hold = 0;

// Chaque pas de rampe dure : STEP_HOLD (33) * overflow (environ 1ms puisque prescaler 64) = environ 33.8ms
// Et puisqu'on a 30 valeurs dans notre rampe, la durée totale d'un cycle est d'environ 1s (30 * 33.8ms = 1014ms)
ISR(TIMER0_OVF_vect) {
    if (++ramp_hold >= 33) {
        ramp_hold = 0;
        OCR0A = ramp[ramp_idx++];
        if (ramp_idx >= sizeof(ramp)) {
            ramp_idx = 0;
        }
    }
}

static void led_pulse_start(void) {
    ramp_idx = 0;
    ramp_hold = 0;

    TCCR0A = _BV(COM0A1) | _BV(WGM01) | _BV(WGM00); // Fast PWM on OC0A
    TCCR0B = _BV(CS01) | _BV(CS00);                 // prescaler 64
    TIMSK0 |= _BV(TOIE0);                           // enable overflow ISR
    OCR0A = 0;
}

static void led_pulse_stop(void) {
    TIMSK0 &= ~_BV(TOIE0);
    TCCR0A = 0;
    TCCR0B = 0;
    OCR0A = 0;
    CONSENT_LED_PORT &= ~(1 << CONSENT_LED_PIN);
}

static bool button_pressed(void) {
    return !(PIND & (1 << CONSENT_BTN_PIN));
}

void user_consent_init(void) {
    CONSENT_LED_DDR |= (1 << CONSENT_LED_PIN);
    CONSENT_LED_PORT &= ~(1 << CONSENT_LED_PIN);

    CONSENT_BTN_DDR &= ~(1 << CONSENT_BTN_PIN);
    CONSENT_BTN_PORT |= (1 << CONSENT_BTN_PIN); // pull-up
}

bool user_consent_request(void) {
    if (AUTO_CONFIRMATION) {
        return true;
    }

    led_pulse_start();

    const uint16_t timeout_ms = 10000;
    uint16_t elapsed = 0;

    while (elapsed < timeout_ms) {
        if (button_pressed()) {
            break;
        }
        _delay_ms(10);
        elapsed += 10;
    }

    led_pulse_stop();

    if (elapsed >= timeout_ms && !button_pressed()) {
        return false;
    }

    while (button_pressed()) {
        _delay_ms(10);
    }
    return true;
}