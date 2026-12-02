#include "flashdb_app.h"
#include <fal.h>

extern int fal_stm32g4_port_check(void);

static struct fdb_kvdb g_kvdb = {0};

static uint32_t default_baudrate = 115200U;

static struct fdb_default_kv_node default_nodes[] = {
    {"baudrate", &default_baudrate, sizeof(default_baudrate)},
};

static struct fdb_default_kv default_kv = {
    .kvs = default_nodes,
    .num = sizeof(default_nodes) / sizeof(default_nodes[0]),
};

fdb_err_t FlashDB_AppInit(void)
{
    /* FAL 2.2.0 不会向上报告底层 ops.init 的错误，因此先主动检查。 */
    if (fal_stm32g4_port_check() != 0) {
        return FDB_INIT_FAILED;
    }

    if (fal_init() <= 0) {
        return FDB_INIT_FAILED;
    }

    return fdb_kvdb_init(&g_kvdb, "env", "fdb_kvdb1", &default_kv, NULL);
}

fdb_err_t FlashDB_SaveU32(const char *key, uint32_t value)
{
    struct fdb_blob blob;

    return fdb_kv_set_blob(
        &g_kvdb, key, fdb_blob_make(&blob, &value, sizeof(value)));
}

bool FlashDB_LoadU32(const char *key, uint32_t *value)
{
    struct fdb_blob blob;

    if (value == NULL) {
        return false;
    }

    return fdb_kv_get_blob(
               &g_kvdb, key, fdb_blob_make(&blob, value, sizeof(*value)))
           == sizeof(*value);
}
