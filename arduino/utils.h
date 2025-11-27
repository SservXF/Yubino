#ifndef UTILS_H
#define UTILS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "uart_buffer.h"

#define CREDENTIAL_ID_SIZE 16
#define PRIVATE_KEY_SIZE 21
#define PUBLIC_KEY_SIZE 40
#define APP_ID_SIZE 20
#define SIGNATURE_SIZE 40

#define AUTO_CONFIRMATION 1

#define MAX_CREDENTIAL_RECORDS 8

/*

    LES ENUMS

*/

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

/*

    LES STRUCTURES DE REQUÊTE

*/

struct MakeCredentialRequest {
    char SHA1[APP_ID_SIZE];
};

struct MakeCredentialResponse {
    char credentialID[CREDENTIAL_ID_SIZE];
    char publicKey[PUBLIC_KEY_SIZE];
};

struct AssertionRequest {
    char SHA1[APP_ID_SIZE];
    char clientDataHash[APP_ID_SIZE];
};

struct AssertionResponse {
    char credentialID[CREDENTIAL_ID_SIZE];
    char signature[SIGNATURE_SIZE];
};

struct ListCredentialsRequest {
    // No additional data
};

struct CredentialEntry {
    char credentialID[CREDENTIAL_ID_SIZE];
    char appIdHash[APP_ID_SIZE];
};
struct ListCredentialsResponse {
    uint8_t count;
    struct CredentialEntry entries[MAX_CREDENTIAL_RECORDS];
};

struct ResetRequest {
    // No additional data
};

struct ResetResponse {
    // No additional data
};

/* 

    LES TRAMES

*/

struct RequestTrame {
    enum CommandKind kind;
};

struct RequestTrameMakeCredential {
    struct RequestTrame base;
    struct MakeCredentialRequest payload;
};

struct RequestTrameGetAssertion {
    struct RequestTrame base;
    struct AssertionRequest payload;
};

struct RequestTrameListCredentials {
    struct RequestTrame base;
};

struct RequestTrameReset {
    struct RequestTrame base;
};

struct ResponseTrame {
    enum CommandKind kind;
    enum ResponseStatus status;
};

struct ResponseTrameMakeCredential {
    struct ResponseTrame base;
    struct MakeCredentialResponse payload;
};

struct ResponseTrameGetAssertion {
    struct ResponseTrame base;
    struct AssertionResponse payload;
};

struct ResponseTrameListCredentials {
    struct ResponseTrame base;
    struct ListCredentialsResponse payload;
};

struct ResponseTrameReset {
    struct ResponseTrame base;
};

/*

    LES FONCTIONS

*/

struct RequestTrame* read_trame(void);
void free_trame(struct RequestTrame* trame);
void send_trame(const struct ResponseTrame* response);
bool send_error_response(enum ResponseStatus status);
#endif