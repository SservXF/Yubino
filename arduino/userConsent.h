#ifndef USER_CONSENT_H
#define USER_CONSENT_H

#include <stdbool.h>
#include "utils.h"

void user_consent_init(void);
bool user_consent_request(void);

#endif