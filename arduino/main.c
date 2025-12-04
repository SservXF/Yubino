#include <avr/interrupt.h>
#include "uart_buffer.h"
#include "utils.h"
#include "credentialGenerator.h"
#include "assertionGenerator.h"
#include "listCredentialsGenerator.h"
#include "userConsent.h"
#include "uECC/RNG.h"

int main(void) {
    uart_buffer_init();
    user_consent_init();
    init_uECC_rng_function();
    credential_store_init();
    /* Pour activer les interruptions */
    sei();

    /* Boucle principale */
    for (;;) {
        struct RequestTrame* request = read_trame();
        if (!request) {
            send_error_response(STATUS_ERR_COMMAND_UNKNOWN);
            continue;
        }
        else if(request->kind == COMMAND_MAKE_CREDENTIAL) {
            if (!user_consent_request()) {
                send_error_response(STATUS_ERR_APPROVAL);
                free(request);
                continue;
            }
            struct RequestTrameMakeCredential* make_cred_req = (struct RequestTrameMakeCredential*)request;
            struct ResponseTrameMakeCredential* response = generate_credential(make_cred_req);
            if (response) {
                send_trame((struct ResponseTrame*)response);
                free(response);
            }
            else {
                /* Si on arrive ici c'est qu'il y a eu une erreur dans le malloc de generate_credential() */
                send_error_response(STATUS_ERR_STORAGE_FULL);
            }
        }
        else if(request->kind == COMMAND_GET_ASSERTION) {
            if (!user_consent_request()) {
                send_error_response(STATUS_ERR_APPROVAL);
                free(request);
                continue;
            }
            struct RequestTrameGetAssertion* get_assert_req = (struct RequestTrameGetAssertion*)request;
            struct ResponseTrameGetAssertion* response = generate_assertion(get_assert_req);
            if (response) {
                send_trame((struct ResponseTrame*)response);
                free(response);
            }
            else {
                /* Si on arrive ici c'est qu'il y a eu une erreur dans le malloc de generate_assertion() */
                send_error_response(STATUS_ERR_STORAGE_FULL);   
            }
        }
        else if(request->kind == COMMAND_LIST_CREDENTIALS) {
            struct ResponseTrameListCredentials* response = generate_list_credentials();
            if (response) {
                send_trame((struct ResponseTrame*)response);
                free(response);
            }
            else {
                /* Si on arrive ici c'est qu'il y a eu une erreur dans le malloc de generate_list_credentials() */
                send_error_response(STATUS_ERR_STORAGE_FULL);
            }
        }
        else if(request->kind == COMMAND_RESET) {
            if (!user_consent_request()) {
                send_error_response(STATUS_ERR_APPROVAL);
                free(request);
                continue;
            }
            credential_store_reset();
            struct ResponseTrameReset response;
            response.base.kind = COMMAND_RESET;
            response.base.status = STATUS_OK;
            send_trame((struct ResponseTrame*)&response);
        }
        else {
            send_error_response(STATUS_ERR_COMMAND_UNKNOWN);
        }
        free(request);
    }
}