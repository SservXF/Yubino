#ifndef ASSERTION_GENERATOR_H
#define ASSERTION_GENERATOR_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "utils.h"
#include "credentialStore.h"
#include "uECC/uECC.h"

/**
 * @brief Génère une assertion basée sur la requête fournie.
 * 
 * L'authenticator reçoit une RequestTrameGetAssertion, il doit :
 * - Attendre l'approbation de l'utilisateur (sauf si AUTO_CONFIRMATION est défini) qui doit appuyer sur un bouton physique.
 * - Rechercher la crédential correspondante à l'AppID (SHA1) dans son stockage.
 * - Si trouvée, générer une signature en utilisant la clé privée associée à la crédential.
 * - Construire une ResponseTrameGetAssertion contenant l'ID de la crédential et la signature.
 */
struct ResponseTrameGetAssertion* generate_assertion(const struct RequestTrameGetAssertion* request);

#endif