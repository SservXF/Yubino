#include <avr/interrupt.h>
#include "uart_buffer.h"
#include "utils.h"
#include "credentialGenerator.h"
#include "assertionGenerator.h"
#include "uECC/RNG.h"

int main(void) {
    uart_buffer_init();
    init_uECC_rng_function();
    credential_store_reset();   // TODO : à retirer parce qu'il faut pas tout effacer à chaque redémarrage
    credential_store_init();
    sei();

    for (;;) {
        struct RequestTrame* request = read_trame();
        if (!request) {
            continue;
        }

        if(request->kind == COMMAND_MAKE_CREDENTIAL) {
            struct RequestTrameMakeCredential* make_cred_req = (struct RequestTrameMakeCredential*)request;
            struct ResponseTrameMakeCredential* response = generate_credential(make_cred_req);
            if (response) {
                send_trame((struct ResponseTrame*)response);
                free(response);
            }
            else {
                uart_buffer_write_byte('1');
            }
        }
        else if(request->kind == COMMAND_GET_ASSERTION) {
            struct RequestTrameGetAssertion* get_assert_req = (struct RequestTrameGetAssertion*)request;
            struct ResponseTrameGetAssertion* response = generate_assertion(get_assert_req);
            if (response) {
                send_trame((struct ResponseTrame*)response);
                free(response);
            }
            else {
                uart_buffer_write_byte('1');
            }
        }
        else {
            uart_buffer_write_byte('1');
        }
        free(request);
    }
}