#ifndef CREDENTIAL_GENERATOR_H
#define CREDENTIAL_GENERATOR_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "uECC/RNG.h"
#include "uECC/uECC.h"
#include "utils.h"
#include "credentialStore.h"

struct PublicPrivateKeyPair {
    char publicKey[PUBLIC_KEY_SIZE];
    char privateKey[PRIVATE_KEY_SIZE];
};

/**
 * @brief Génère une paire de clés publique/privée en utilisant l'algorithme ECDSA secp160r1.
 * 
 * @return struct PublicPrivateKeyPair La paire de clés générée.
 */
struct PublicPrivateKeyPair generate_key_pair(void);

bool generate_credential_id(char credentialID[CREDENTIAL_ID_SIZE]);

/**
 * @brief Génère une crédential basée sur la requête fournie.
 * 
 * L'authenticator reçoit une RequestTrameMakeCredential stockant le SHA1(APP_ID), il doit :
 * - Attendre l'approbation de l'utilisateur (sauf si AUTO_CONFIRMATION est défini) qui doit appuyer sur un bouton physique.
 * - Générer une nouvelle paire de clés publique/privée (ECDSA secp160r1)
 * - Générer un credentialID unique.
 * - Stocker le tuple (SHA1(APP_ID), credentialID, clé privée) dans son stockage persistant.
 * - Construire une ResponseTrameMakeCredential contenant le credentialID et la clé publique.
 */
struct ResponseTrameMakeCredential* generate_credential(const struct RequestTrameMakeCredential* request);

#endif