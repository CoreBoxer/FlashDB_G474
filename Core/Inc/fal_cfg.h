#ifndef _FAL_CFG_H_
#define _FAL_CFG_H_

#define FAL_DEBUG 1
#define FAL_PART_HAS_TABLE_CFG

extern const struct fal_flash_dev stm32g4_onchip_flash;

#define FAL_FLASH_DEV_TABLE                     \
{                                               \
    &stm32g4_onchip_flash,                      \
}

#define FAL_PART_TABLE                                                   \
{                                                                        \
    {FAL_PART_MAGIC_WORD, "fdb_kvdb1", "stm32g4_onchip",                 \
     480U * 1024U, 32U * 1024U, 0},                                      \
}

#endif /* _FAL_CFG_H_ */
