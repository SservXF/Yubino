#include "listCredentialsGenerator.h"

/**
 * @brief Génère une trame de réponse pour la commande LIST_CREDENTIALS.
 * 
 * Cette fonction récupère tous les enregistrements de crédential stockés et les inclut dans la trame de réponse.
 *
 * @return struct ResponseTrameListCredentials* Pointeur vers la trame de réponse générée.
 */
struct ResponseTrameListCredentials* generate_list_credentials(void) {
    struct ResponseTrameListCredentials* response = malloc(sizeof(*response));
    if (!response) {
        return NULL;
    }

    response->base.kind = COMMAND_LIST_CREDENTIALS;
    response->base.status = STATUS_OK;
    response->payload.count = 0;
    memset(response->payload.entries, 0, sizeof(response->payload.entries));

    struct CredentialRecord tmp[MAX_CREDENTIAL_RECORDS];
    uint8_t stored = credential_store_copy_all(tmp, MAX_CREDENTIAL_RECORDS);

    for (uint8_t i = 0; i < stored; ++i) {
        memcpy(response->payload.entries[i].credentialID, tmp[i].credentialId, CREDENTIAL_ID_SIZE);
        memcpy(response->payload.entries[i].appIdHash, tmp[i].appIdHash, APP_ID_SIZE);
    }
    response->payload.count = stored;
    return response;
}