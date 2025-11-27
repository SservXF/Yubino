#ifndef CREDENTIAL_STORE_H
#define CREDENTIAL_STORE_H

#include <stdbool.h>
#include <avr/eeprom.h>
#include "utils.h"

struct CredentialRecord {
    char appIdHash[APP_ID_SIZE];
    char credentialId[CREDENTIAL_ID_SIZE];
    char privateKey[PRIVATE_KEY_SIZE];
};

void credential_store_reset(void);
void credential_store_init(void);
bool credential_store_save(const struct CredentialRecord* record);
bool credential_store_find_by_appid(const char appIdHash[APP_ID_SIZE], struct CredentialRecord* out);
uint8_t credential_store_copy_all(struct CredentialRecord* buffer, uint8_t max_records);

#endif