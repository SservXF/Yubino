#ifndef LIST_CREDENTIALS_GENERATOR_H
#define LIST_CREDENTIALS_GENERATOR_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "utils.h"
#include "credentialStore.h"

/**
 * @brief Génère une trame de réponse pour la commande LIST_CREDENTIALS.
 * 
 * Cette fonction récupère tous les enregistrements de crédential stockés et les inclut dans la trame de réponse.
 *
 * @return struct ResponseTrameListCredentials* Pointeur vers la trame de réponse générée.
 */
struct ResponseTrameListCredentials* generate_list_credentials(void);

#endif