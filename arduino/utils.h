#ifndef UTILS_H
#define UTILS_H

#include <stdint.h>
#include <stddef.h>

#define CREDENTIAL_ID_SIZE 16
#define PUBLIC_KEY_SIZE 40
#define APP_ID_SIZE 20
#define SIGNATURE_SIZE 40

enum CommandKind {
    COMMAND_LIST_CREDENTIALS = 0,
    COMMAND_MAKE_CREDENTIAL = 1,
    COMMAND_GET_ASSERTION = 2,
    COMMAND_RESET = 3
};

enum ResponseStatus {
    STATUS_OK = 0,
    STATUS_ERR_COMMAND_UNKNOWN = 1,
    STATUS_ERR_CRYPTO_FAILED = 2,
    STATUS_ERR_BAD_PARAMETER = 3,
    STATUS_ERR_NOT_FOUND = 4,
    STATUS_ERR_STORAGE_FULL = 5,
    STATUS_ERR_APPROVAL = 6
};

struct MakeCredentialRequest {
    char SHA1[APP_ID_SIZE];
    // kind = COMMAND_MAKE_CREDENTIAL
};

struct MakeCredentialResponse {
    char credentialID[CREDENTIAL_ID_SIZE];
    char publicKey[PUBLIC_KEY_SIZE];
};

struct AssertionRequest {
    char SHA1[APP_ID_SIZE];
    char clientDataHash[APP_ID_SIZE];
    // kind = COMMAND_GET_ASSERTION
};

struct AssertionResponse {
    char credentialID[CREDENTIAL_ID_SIZE];
    char signature[SIGNATURE_SIZE];
    // 1 = ERROR, 0 = OK
};

struct ListCredentialsRequest {
    // No additional data
    // kind = COMMAND_LIST_CREDENTIALS
};

struct CredentialEntry {
    char credentialID[CREDENTIAL_ID_SIZE];
    char SHA1[APP_ID_SIZE];
};
struct ListCredentialsResponse {
    uint8_t numCredentials;
    struct CredentialEntry* credentials;
    // kind = COMMAND_LIST_CREDENTIALS
};

struct ResetRequest {
    // No additional data
    // kind = COMMAND_RESET
};

struct ResetResponse {
    // No additional data
    // 1 = ERROR, 0 = OK
};

struct RequestTrame {
    enum CommandKind kind;  // Pour indiquer le type de commande et donc quelle structure utiliser
    union {
        struct MakeCredentialRequest makeCredential;
        struct AssertionRequest getAssertion;
        struct ListCredentialsRequest listCredentials;
        struct ResetRequest reset;
    } data;
};

struct ResponseTrame {
    enum CommandKind kind;          // Pour indiquer le type de commande et donc quelle structure utiliser
    enum ResponseStatus status;     // Pour indiquer le statut de la réponse
    union {
        struct MakeCredentialResponse makeCredential;
        struct AssertionResponse getAssertion;
        struct ListCredentialsResponse listCredentials;
        struct ResetResponse reset;
    } data;
};

struct RequestTrame read_trame(void);
void send_trame(struct ResponseTrame response);
#endif