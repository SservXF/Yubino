#ifndef CREDENTIAL_STORE_H
#define CREDENTIAL_STORE_H

#include <stdbool.h>
#include <avr/eeprom.h>
#include "utils.h"

/**
 * @brief Représente un enregistrement de crédential stocké dans la mémoire EEPROM.
 */
struct CredentialRecord {
    char appIdHash[APP_ID_SIZE];
    char credentialId[CREDENTIAL_ID_SIZE];
    char privateKey[PRIVATE_KEY_SIZE];
};

/**
 * @brief Réinitialise le stockage des crédentials en effaçant tous les enregistrements.
 */
void credential_store_reset(void);

/**
 * @brief Initialise le stockage des crédentials.
 * 
 * Cette fonction doit être appelée au démarrage pour s'assurer que le stockage est dans un état cohérent.
 */
void credential_store_init(void);

/**
 * @brief Sauvegarde un enregistrement de crédential dans le stockage persistant.
 * 
 * Si un enregistrement avec le même appIdHash existe déjà, il est mis à jour.
 * Sinon, un nouvel enregistrement est ajouté si l'espace le permet.
 * 
 * @return bool true si l'enregistrement a été sauvegardé avec succès, false sinon.
 */
bool credential_store_save(const struct CredentialRecord* record);

/**
 * @brief Recherche un enregistrement de crédential par son appIdHash.
 * 
 * @param appIdHash Le hash de l'AppID à rechercher.
 * @param out Pointeur vers une structure CredentialRecord où le résultat sera stocké si trouvé.
 * @return bool true si l'enregistrement a été trouvé, false sinon.
 */
bool credential_store_find_by_appid(const char appIdHash[APP_ID_SIZE], struct CredentialRecord* out);

/**
 * @brief Copie tous les enregistrements de crédential dans un buffer fourni.
 * 
 * @param buffer Pointeur vers un tableau de CredentialRecord où les enregistrements seront copiés.
 * @param max_records Le nombre maximum d'enregistrements que le buffer peut contenir.
 * @return uint8_t Le nombre d'enregistrements effectivement copiés dans le buffer.
 */
uint8_t credential_store_copy_all(struct CredentialRecord* buffer, uint8_t max_records);

#endif