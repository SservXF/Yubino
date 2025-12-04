#ifndef UECC_RNG_H
#define UECC_RNG_H

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <stddef.h>
#include <stdbool.h>

#include "uECC.h"

/**
 * @brief Remplit le tampon spécifié avec des octets aléatoires.
 */
bool rng_get_bytes(uint8_t* buffer, size_t length);

/**
 * @brief Initialise la fonction de génération de nombres aléatoires pour la bibliothèque uECC.
 * Cette fonction doit être appelée avant toute opération cryptographique utilisant uECC.
 * 
 * On mettra à jour cette fonction via uECC_set_rng(uECC_RNG_Function rng_function);
 * 
 * On utilisera des périphériques comme l’ADC ou un timer pour collecter de l’entropie.
 */
void init_uECC_rng_function(void);

#endif