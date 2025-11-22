#include "assertionGenerator.h"

struct ResponseTrameGetAssertion* generate_assertion(const struct RequestTrameGetAssertion* request) {
    struct ResponseTrameGetAssertion* response = malloc(sizeof(*response));
    if (!response) {
        return NULL;
    }

    response->base.kind = COMMAND_GET_ASSERTION;
    response->base.status = STATUS_OK;

    struct CredentialRecord record;
    if (!credential_store_find_by_appid(request->payload.SHA1, &record)) {
        return NULL;
    }
    memcpy(response->payload.credentialID, record.credentialId, CREDENTIAL_ID_SIZE);

    for (size_t i = 0; i < SIGNATURE_SIZE; i++) {
        response->payload.signature[i] = (char)(rand() % 256);
    }

    return response;
}