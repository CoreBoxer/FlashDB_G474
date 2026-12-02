#ifndef FLASHDB_APP_H
#define FLASHDB_APP_H

#include <stdbool.h>
#include <stdint.h>
#include <flashdb.h>

fdb_err_t FlashDB_AppInit(void);
fdb_err_t FlashDB_SaveU32(const char *key, uint32_t value);
bool FlashDB_LoadU32(const char *key, uint32_t *value);

#endif
