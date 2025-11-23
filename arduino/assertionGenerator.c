#include "assertionGenerator.h"

struct ResponseTrameGetAssertion* generate_assertion(const struct RequestTrameGetAssertion* request) {
    struct ResponseTrameGetAssertion* response = malloc(sizeof(*response));
    if (!response) {
        return NULL;
    }

    struct CredentialRecord record;
    if (!credential_store_find_by_appid(request->payload.SHA1, &record)) {
        return NULL;
    }

    response->base.kind = COMMAND_GET_ASSERTION;
    response->base.status = STATUS_OK;
    memcpy(response->payload.credentialID, record.credentialId, CREDENTIAL_ID_SIZE);

    const struct uECC_Curve_t* curve = uECC_secp160r1();

    if (!uECC_sign((const uint8_t*)record.privateKey,
                   (const uint8_t*)request->payload.clientDataHash,
                   APP_ID_SIZE,
                   (uint8_t*)response->payload.signature,
                   curve)) {
        free(response);
        return NULL;
    }

    return response;
}