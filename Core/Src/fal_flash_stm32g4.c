#include <fal.h>
#include "stm32g4xx_hal.h"

#include <stdint.h>
#include <string.h>

/*
 * 示例配置：STM32G474xE，512 KB，DBANK=1。
 * G474xB/xC 型号请把容量改为 128/256 KB。
 */
#ifndef STM32G4_FLASH_SIZE_BYTES
#define STM32G4_FLASH_SIZE_BYTES       (512UL * 1024UL)
#endif

#define STM32G4_FLASH_BASE             (0x08000000UL)
#define STM32G4_FLASH_BANK_SIZE         (STM32G4_FLASH_SIZE_BYTES / 2UL)
#define STM32G4_FLASH_PAGE_SIZE         (2UL * 1024UL)
#define STM32G4_FLASH_WRITE_SIZE        8U

static int g4_range_valid(long offset, size_t size)
{
    uint64_t off;

    if (offset < 0) {
        return 0;
    }

    off = (uint64_t)offset;

    if (off > STM32G4_FLASH_SIZE_BYTES) {
        return 0;
    }

    return ((uint64_t)size <=
            ((uint64_t)STM32G4_FLASH_SIZE_BYTES - off));
}

/*
 * FAL 2.2.0 的 flash init callback 返回值没有被 fal_init() 检查，
 * 所以应用初始化时也应主动调用本函数。
 */
int fal_stm32g4_port_check(void)
{
#if defined(FLASH_OPTR_DBANK)
    if ((FLASH->OPTR & FLASH_OPTR_DBANK) == 0U) {
        return -1;  /* 本驱动要求双 Bank */
    }
#else
    return -1;
#endif

#if defined(FLASH_SIZE)
    if ((uint32_t)FLASH_SIZE != STM32G4_FLASH_SIZE_BYTES) {
        return -1;  /* 当前配置容量与实际芯片不一致 */
    }
#endif

#if defined(SYSCFG_MEMRMP_FB_MODE)
    __HAL_RCC_SYSCFG_CLK_ENABLE();

    if ((SYSCFG->MEMRMP & SYSCFG_MEMRMP_FB_MODE) != 0U) {
        return -1;  /* 本示例要求未启用 Bank Swap */
    }
#endif

    return 0;
}

static int g4_flash_init(void)
{
    return fal_stm32g4_port_check();
}

static int g4_flash_read(long offset, uint8_t *buf, size_t size)
{
    uint32_t address;

    if (!g4_range_valid(offset, size) || (size > 0U && buf == NULL)) {
        return -1;
    }

    if (size == 0U) {
        return 0;
    }

    address = STM32G4_FLASH_BASE + (uint32_t)offset;
    memcpy(buf, (const void *)(uintptr_t)address, size);

    return (int)size;
}

static int g4_flash_write(long offset, const uint8_t *buf, size_t size)
{
    uint32_t address;
    int result = -1;

    if (!g4_range_valid(offset, size) || (size > 0U && buf == NULL)) {
        return -1;
    }

    if (size == 0U) {
        return 0;
    }

    /* G4 标准编程要求地址和长度按 8 字节对齐。 */
    if ((((uint32_t)offset % STM32G4_FLASH_WRITE_SIZE) != 0U) ||
        ((size % STM32G4_FLASH_WRITE_SIZE) != 0U)) {
        return -1;
    }

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return -1;
    }

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_SR_ERRORS);

    address = STM32G4_FLASH_BASE + (uint32_t)offset;

    for (size_t i = 0; i < size; i += STM32G4_FLASH_WRITE_SIZE) {
        uint64_t double_word;

        /* G4 是小端 Cortex-M；用 memcpy 避免非对齐的 uint64_t 读取。 */
        memcpy(&double_word, &buf[i], sizeof(double_word));

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,
                              address + (uint32_t)i,
                              double_word) != HAL_OK) {
            goto exit;
        }

        if (*(volatile const uint64_t *)(uintptr_t)(address + (uint32_t)i)
                != double_word) {
            goto exit;
        }
    }

    result = (int)size;

exit:
    (void)HAL_FLASH_Lock();
    return result;
}

static int g4_flash_erase(long offset, size_t size)
{
    uint32_t address;
    uint32_t end_address;
    int result = -1;

    if (!g4_range_valid(offset, size)) {
        return -1;
    }

    if (size == 0U) {
        return 0;
    }

    /* 只允许整页擦除，避免越界擦到相邻分区。 */
    if ((((uint32_t)offset % STM32G4_FLASH_PAGE_SIZE) != 0U) ||
        ((size % STM32G4_FLASH_PAGE_SIZE) != 0U)) {
        return -1;
    }

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return -1;
    }

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_SR_ERRORS);

    address = STM32G4_FLASH_BASE + (uint32_t)offset;
    end_address = address + (uint32_t)size;

    while (address < end_address) {
        FLASH_EraseInitTypeDef erase = {0};
        uint32_t page_error = 0xFFFFFFFFU;
        uint32_t bank;
        uint32_t page;
        uint32_t bank_offset;

        if (address < (STM32G4_FLASH_BASE + STM32G4_FLASH_BANK_SIZE)) {
            bank = FLASH_BANK_1;
            bank_offset = address - STM32G4_FLASH_BASE;
        } else {
            bank = FLASH_BANK_2;
            bank_offset =
                address - (STM32G4_FLASH_BASE + STM32G4_FLASH_BANK_SIZE);
        }

        page = bank_offset / STM32G4_FLASH_PAGE_SIZE;

        erase.TypeErase = FLASH_TYPEERASE_PAGES;
        erase.Banks     = bank;
        erase.Page      = page;
        erase.NbPages   = 1U;

        if (HAL_FLASHEx_Erase(&erase, &page_error) != HAL_OK) {
            goto exit;
        }

        address += STM32G4_FLASH_PAGE_SIZE;
    }

    result = (int)size;

exit:
    (void)HAL_FLASH_Lock();
    return result;
}

const struct fal_flash_dev stm32g4_onchip_flash =
{
    .name       = "stm32g4_onchip",
    .addr       = STM32G4_FLASH_BASE,
    .len        = STM32G4_FLASH_SIZE_BYTES,
    .blk_size   = STM32G4_FLASH_PAGE_SIZE,
    .ops        = {
        .init  = g4_flash_init,
        .read  = g4_flash_read,
        .write = g4_flash_write,
        .erase = g4_flash_erase,
    },
    .write_gran = 64,
};
