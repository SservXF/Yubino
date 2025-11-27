#include "credentialGenerator.h"

/**
 * @brief Génère une paire de clés publique/privée en utilisant l'algorithme ECDSA secp160r1.
 * 
 * @return struct PublicPrivateKeyPair La paire de clés générée.
 */
struct PublicPrivateKeyPair generate_key_pair(void) {
    struct PublicPrivateKeyPair pair;
    const struct uECC_Curve_t* curve = uECC_secp160r1();

    memset(&pair, 0, sizeof(pair));

    if (!uECC_make_key((uint8_t*)pair.publicKey,
                       (uint8_t*)pair.privateKey,
                       curve)) {
        return pair;
    }
    return pair;
}

bool generate_credential_id(char credentialID[CREDENTIAL_ID_SIZE]) {
    if (!credentialID) {
        return false;
    }
    if (!rng_get_bytes((uint8_t*)credentialID, CREDENTIAL_ID_SIZE)) {
        return false;
    }

    bool all_zero = true;
    for (uint8_t i = 0; i < CREDENTIAL_ID_SIZE; ++i) {
        if (credentialID[i] != 0) {
            all_zero = false;
            break;
        }
    }
    if (all_zero) {
        credentialID[0] = 0x01;
    }
    return true;
}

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
struct ResponseTrameMakeCredential* generate_credential(const struct RequestTrameMakeCredential* request) {
    // TODO : au lieu de malloc tout de suite, vérifier déjà si la crypto et le stockage vont bien marcher
    // comme ça si ça marche pas, au lieu de renvoyer des structure complètement alloué (on gaspille de la mémoire),
    // mais juste avec le kind et status rempli, on renverra plutot une structure ResponseTrame, qui va seulement allouer le kind et status
    // (ou voir meme retirer le kind aussi de la structure ResponseTrame, puisqu'en cas d'erreur on s'en fiche du kind)
    struct ResponseTrameMakeCredential* response = malloc(sizeof(*response));
    if (!response) {
        return NULL;
    }

    response->base.kind = COMMAND_MAKE_CREDENTIAL;
    response->base.status = STATUS_OK;

    struct PublicPrivateKeyPair keyPair = generate_key_pair();
    if (!generate_credential_id(response->payload.credentialID)) {
        response->base.status = STATUS_ERR_CRYPTO_FAILED;
        return response;
    }

    struct CredentialRecord record;
    memcpy(record.appIdHash, request->payload.SHA1, APP_ID_SIZE);
    memcpy(record.credentialId, response->payload.credentialID, CREDENTIAL_ID_SIZE);
    memcpy(record.privateKey, keyPair.privateKey, PRIVATE_KEY_SIZE);

    if (!credential_store_save(&record)) {
        response->base.status = STATUS_ERR_STORAGE_FULL;
        return response;
    }

    memcpy(response->payload.publicKey, keyPair.publicKey, PUBLIC_KEY_SIZE);
    return response;
}