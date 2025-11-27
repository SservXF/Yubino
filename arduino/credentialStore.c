#include "credentialStore.h"

static struct CredentialRecord EEMEM g_records[MAX_CREDENTIAL_RECORDS];
static uint8_t EEMEM g_record_count = 0;

/**
 * @brief Réinitialise le stockage des crédentials en effaçant tous les enregistrements.
 */
void credential_store_reset(void) {
    uint8_t zero = 0;
    eeprom_write_byte(&g_record_count, 0);
    struct CredentialRecord empty = {0};
    for (uint8_t i = 0; i < MAX_CREDENTIAL_RECORDS; ++i) {
        eeprom_update_block(&empty, &g_records[i], sizeof(empty));
    }
}

/**
 * @brief Initialise le stockage des crédentials.
 * 
 * Cette fonction doit être appelée au démarrage pour s'assurer que le stockage est dans un état cohérent.
 */
void credential_store_init(void) {
    uint8_t count = eeprom_read_byte(&g_record_count);
    if (count > MAX_CREDENTIAL_RECORDS) {
        eeprom_write_byte(&g_record_count, 0);
    }
}

/**
 * @brief Sauvegarde un enregistrement de crédential dans le stockage persistant.
 * 
 * Si un enregistrement avec le même appIdHash existe déjà, il est mis à jour.
 * Sinon, un nouvel enregistrement est ajouté si l'espace le permet.
 * 
 * @return bool true si l'enregistrement a été sauvegardé avec succès, false sinon.
 */
bool credential_store_save(const struct CredentialRecord* record) {
    if (!record) return false;

    uint8_t count = eeprom_read_byte(&g_record_count);
    if (count > MAX_CREDENTIAL_RECORDS) {
        count = 0;
        eeprom_write_byte(&g_record_count, 0);
    }

    for (uint8_t i = 0; i < count; ++i) {
        struct CredentialRecord tmp;
        eeprom_read_block(&tmp, &g_records[i], sizeof(tmp));
        if (memcmp(tmp.appIdHash, record->appIdHash, APP_ID_SIZE) == 0) {
            eeprom_update_block(record, &g_records[i], sizeof(*record));
            return true;
        }
    }

    if (count >= MAX_CREDENTIAL_RECORDS) {
        return false; // un STATUS_ERR_STORAGE_FULL devrait être retourné dans notre trame puisque le stockage est plein
    }

    eeprom_update_block(record, &g_records[count], sizeof(*record));
    eeprom_write_byte(&g_record_count, count + 1);
    return true;
}

/**
 * @brief Recherche un enregistrement de crédential par son appIdHash.
 * 
 * @param appIdHash Le hash de l'AppID à rechercher.
 * @param out Pointeur vers une structure CredentialRecord où le résultat sera stocké si trouvé.
 * @return bool true si l'enregistrement a été trouvé, false sinon.
 */
bool credential_store_find_by_appid(const char appIdHash[APP_ID_SIZE], struct CredentialRecord* out) {
    if (!appIdHash || !out) return false;

    uint8_t count = eeprom_read_byte(&g_record_count);
    for (uint8_t i = 0; i < count; ++i) {
        struct CredentialRecord tmp;
        eeprom_read_block(&tmp, &g_records[i], sizeof(tmp));
        if (memcmp(tmp.appIdHash, appIdHash, APP_ID_SIZE) == 0) {
            *out = tmp;
            return true;
        }
    }
    return false;
}

/**
 * @brief Copie tous les enregistrements de crédential dans un buffer fourni.
 * 
 * @param buffer Pointeur vers un tableau de CredentialRecord où les enregistrements seront copiés.
 * @param max_records Le nombre maximum d'enregistrements que le buffer peut contenir.
 * @return uint8_t Le nombre d'enregistrements effectivement copiés dans le buffer.
 */
uint8_t credential_store_copy_all(struct CredentialRecord* buffer, uint8_t max_records) {
    if (!buffer || max_records == 0) {
        return 0;
    }

    uint8_t count = eeprom_read_byte(&g_record_count);
    if (count > MAX_CREDENTIAL_RECORDS) {
        count = 0;
        eeprom_write_byte(&g_record_count, 0);
    }

    uint8_t to_copy = (count < max_records) ? count : max_records;
    for (uint8_t i = 0; i < to_copy; ++i) {
        eeprom_read_block(&buffer[i], &g_records[i], sizeof(struct CredentialRecord));
    }
    return to_copy;
}