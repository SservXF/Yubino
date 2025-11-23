#include "credentialStore.h"

static struct CredentialRecord EEMEM g_records[MAX_RECORDS];
static uint8_t EEMEM g_record_count = 0;

void credential_store_reset(void) {
    uint8_t zero = 0;
    eeprom_write_byte(&g_record_count, 0);
    struct CredentialRecord empty = {0};
    for (uint8_t i = 0; i < MAX_RECORDS; ++i) {
        eeprom_update_block(&empty, &g_records[i], sizeof(empty));
    }
}

void credential_store_init(void) {
    uint8_t count = eeprom_read_byte(&g_record_count);
    if (count > MAX_RECORDS) {
        eeprom_write_byte(&g_record_count, 0);
    }
}

bool credential_store_save(const struct CredentialRecord* record) {
    if (!record) return false;

    uint8_t count = eeprom_read_byte(&g_record_count);
    if (count >= MAX_RECORDS) {
        return false;
    }
    eeprom_update_block(record, &g_records[count], sizeof(*record));
    eeprom_write_byte(&g_record_count, count + 1);
    return true;
}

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