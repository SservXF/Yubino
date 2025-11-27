#include "utils.h"

static uint8_t uart_read_u8(void) {
    uint8_t byte = 0;
    uart_buffer_read_byte(&byte);
    return byte;
}

static void uart_read_exact(void* dst, size_t len) {
    if (len == 0) {
        return;
    }
    uart_buffer_read((uint8_t*)dst, (uint16_t)len);
}

static void uart_write_u8(uint8_t value) {
    uart_buffer_write_byte(value);
}

static void uart_write_exact(const void* src, size_t len) {
    if (len == 0) {
        return;
    }
    uart_buffer_write((const uint8_t*)src, (uint16_t)len);
}

/**
 * @brief Lit une trame de requête depuis l'UART.
 * 
 * Cette fonction lit les données reçues via l'UART et les interprète comme une trame de requête.
 * Elle alloue dynamiquement la mémoire nécessaire pour stocker la trame et ses données associées.
 * @return Un pointeur vers la trame de requête allouée dynamiquement, ou NULL en cas d'erreur.
 */
struct RequestTrame* read_trame(void) {
    uint8_t kind_byte = uart_read_u8();
    switch (kind_byte) {
    case COMMAND_MAKE_CREDENTIAL: {
        struct RequestTrameMakeCredential* req = malloc(sizeof(*req));
        if (!req) return NULL;
        req->base.kind = COMMAND_MAKE_CREDENTIAL;
        uart_read_exact(req->payload.SHA1, APP_ID_SIZE);
        return &req->base;
    }
    case COMMAND_GET_ASSERTION: {
        struct RequestTrameGetAssertion* req = malloc(sizeof(*req));
        if (!req) return NULL;
        req->base.kind = COMMAND_GET_ASSERTION;
        uart_read_exact(req->payload.SHA1, APP_ID_SIZE);
        uart_read_exact(req->payload.clientDataHash, APP_ID_SIZE);
        return &req->base;
    }
    case COMMAND_LIST_CREDENTIALS: {
        struct RequestTrameListCredentials* req = malloc(sizeof(*req));
        if (!req) return NULL;
        req->base.kind = COMMAND_LIST_CREDENTIALS;
        return &req->base;
    }
    case COMMAND_RESET: {
        struct RequestTrameReset* req = malloc(sizeof(*req));
        if (!req) return NULL;
        req->base.kind = COMMAND_RESET;
        return &req->base;
    }
    default:
        return NULL;
    }
}

/**
 * @brief Libère la mémoire allouée pour une trame de requête.
 * 
 * Cette fonction libère la mémoire allouée pour une trame de requête.
 * @param trame Pointeur vers la trame de requête à libérer.
 */
void free_trame(struct RequestTrame* trame) {
    free(trame);
}

/**
 * @brief Envoie une trame de réponse via l'UART.
 * 
 * Cette fonction envoie une trame de réponse via l'UART.
 * La logique d'envoi dépendra du type de trame (kind).
 * 
 * @param response Pointeur vers la trame de réponse à envoyer.
 */
void send_trame(const struct ResponseTrame* response) {
    if (!response) return;

    uart_write_u8((uint8_t)response->status);
    if (response->status != STATUS_OK) {
        return;
    }

    switch (response->kind) {
    case COMMAND_MAKE_CREDENTIAL: {
        const struct ResponseTrameMakeCredential* resp = (const struct ResponseTrameMakeCredential*)response;
        uart_write_exact(resp->payload.credentialID, CREDENTIAL_ID_SIZE);
        uart_write_exact(resp->payload.publicKey, PUBLIC_KEY_SIZE);
        break;
    }
    case COMMAND_GET_ASSERTION: {
        const struct ResponseTrameGetAssertion* resp = (const struct ResponseTrameGetAssertion*)response;
        uart_write_exact(resp->payload.credentialID, CREDENTIAL_ID_SIZE);
        uart_write_exact(resp->payload.signature, SIGNATURE_SIZE);
        break;
    }
    case COMMAND_LIST_CREDENTIALS: {
        const struct ResponseTrameListCredentials* resp = (const struct ResponseTrameListCredentials*)response;
        uint8_t count = resp->payload.entries ? resp->payload.count : 0;
        uart_write_u8(count);
        if (!resp->payload.entries) break;
        for (uint8_t i = 0; i < count; ++i) {
            uart_write_exact(resp->payload.entries[i].credentialID, CREDENTIAL_ID_SIZE);
            uart_write_exact(resp->payload.entries[i].appIdHash, APP_ID_SIZE);
        }
        break;
    }
    case COMMAND_RESET:
        // Il faut juste envoyer le status, pas de payload supplémentaire
        break;
    default:
        break;
    }
}

/**
 * @brief Envoie une trame d'erreur via l'UART.
 * 
 * Cette fonction envoie une trame d'erreur via l'UART.
 * @param status Le statut d'erreur à envoyer.
 * @return true si une trame d'erreur a été envoyée, false sinon.
 */
bool send_error_response(enum ResponseStatus status) {
    if (status == STATUS_OK) {
        return false;
    }
    struct ResponseTrame response = {
        .kind = 0xFF,   // On s'en fiche du kind ici, il faut surtout préciser le status de l'erreur
        .status = status
    };
    send_trame(&response);
    return true;
}