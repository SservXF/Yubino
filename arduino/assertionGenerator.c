#include "assertionGenerator.h"

struct ResponseTrameGetAssertion* generate_assertion(const struct RequestTrameGetAssertion* request) {
    struct ResponseTrameGetAssertion* response = malloc(sizeof(*response));
    if (!response) {
        return NULL;
    }

    response->base.kind = COMMAND_GET_ASSERTION;
    response->base.status = STATUS_OK;

    // Génération fictive de l'ID de crédential et de la signature
    for (size_t i = 0; i < CREDENTIAL_ID_SIZE; i++) {
        response->payload.credentialID[i] = (char)(rand() % 256);
    }
    for (size_t i = 0; i < SIGNATURE_SIZE; i++) {
        response->payload.signature[i] = (char)(rand() % 256);
    }

    return response;
}