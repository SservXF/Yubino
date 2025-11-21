#include <string.h>
#include "utils.h"
#include "uart_buffer.h"

/**
 * @brief Cette fonction va lire dans l'UART le caractère de commande
 * et retourner la trame de requête correspondante.
 * Pour cela, une fois après avoir lu le caractère de commande,
 * il faut continuer de lire dans l'UART les autres champs de la trame
 * en fonction du type de commande.
 * @param command Le caractère de commande lu dans l'UART
 * @return La trame de requête correspondante au caractère de commande
 */
struct RequestTrame read_trame(void) {
    struct RequestTrame trame;
    // ne pas oublier de gérer le sizeof(trame) pour ne pas allouer plus de mémoire que nécessaire
    memset(&trame, 0, sizeof(trame));

    switch (command) {
    }

    return trame;
}

/**
 * @brief Cette fonction va envoyer dans l'UART la trame de requête
 * passée en paramètre.
 * Pour cela, il faut écrire dans l'UART le caractère de commande
 * suivi des autres champs de la trame en fonction du type de commande.
 * @param request La trame de requête à envoyer dans l'UART
 */
void send_trame(struct ResponseTrame response) {

}