#ifndef USER_CONSENT_H
#define USER_CONSENT_H

#include <stdbool.h>
#include "utils.h"

/**
 * @brief Initialise le matériel pour la gestion du consentement utilisateur.
 * 
 * Configure la broche LED en sortie et la broche bouton en entrée avec pull-up interne.
 */
void user_consent_init(void);

/**
 * @brief Demande le consentement de l'utilisateur.
 * 
 * Si AUTO_CONFIRMATION est défini, retourne immédiatement true.
 * Sinon, démarre la pulsation de la LED et attend que l'utilisateur appuie sur le bouton
 * ou que le timeout (10s) expire.
 * 
 * @return true si le consentement est accordé (bouton pressé), false si timeout expiré.
 */
bool user_consent_request(void);

#endif