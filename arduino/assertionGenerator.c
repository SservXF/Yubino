#include "assertionGenerator.h"

/**
 * @brief Génère une assertion basée sur la requête fournie.
 * 
 * L'authenticator reçoit une RequestTrameGetAssertion, il doit :
 * - Attendre l'approbation de l'utilisateur (sauf si AUTO_CONFIRMATION est défini) qui doit appuyer sur un bouton physique.
 * - Rechercher la crédential correspondante à l'AppID (SHA1) dans son stockage.
 * - Si trouvée, générer une signature en utilisant la clé privée associée à la crédential.
 * - Construire une ResponseTrameGetAssertion contenant l'ID de la crédential et la signature.
 */
struct ResponseTrameGetAssertion* generate_assertion(const struct RequestTrameGetAssertion* request) {
    struct ResponseTrameGetAssertion* response = malloc(sizeof(*response));
    if (!response) {
        return NULL;
    }

    response->base.kind = COMMAND_GET_ASSERTION;

    struct CredentialRecord record;
    if (!credential_store_find_by_appid(request->payload.SHA1, &record)) {
        response->base.status = STATUS_ERR_NOT_FOUND;
        return response;
    }

    response->base.status = STATUS_OK;
    memcpy(response->payload.credentialID, record.credentialId, CREDENTIAL_ID_SIZE);

    const struct uECC_Curve_t* curve = uECC_secp160r1();

    if (!uECC_sign((const uint8_t*)record.privateKey,
                   (const uint8_t*)request->payload.clientDataHash,
                   APP_ID_SIZE,
                   (uint8_t*)response->payload.signature,
                   curve)) {
        response->base.status = STATUS_ERR_CRYPTO_FAILED;
        return response;
    }

    return response;
}