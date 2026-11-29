#include "drivers/flash.h"

#include "drivers/timebase.h"
#include "stm32f1xx.h"

#define FLASH_OPERATION_TIMEOUT_MS 200U
#define FLASH_ERROR_FLAGS (FLASH_SR_PGERR | FLASH_SR_WRPRTERR)

static void unlock(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0U)
    {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
}

static void lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

/* Wait for the running operation, then report and clear its result flags. */
static bool wait_until_done(void)
{
    const uint32_t started_ms = timebase_millis();
    bool ok;

    while ((FLASH->SR & FLASH_SR_BSY) != 0U)
    {
        if ((uint32_t)(timebase_millis() - started_ms) > FLASH_OPERATION_TIMEOUT_MS)
        {
            return false;
        }
    }
    ok = (FLASH->SR & FLASH_ERROR_FLAGS) == 0U;
    FLASH->SR = FLASH_SR_EOP | FLASH_ERROR_FLAGS; /* cleared by writing 1 */
    return ok;
}

bool flash_erase_page(uint32_t address)
{
    bool ok;

    unlock();
    ok = wait_until_done();
    if (ok)
    {
        FLASH->CR |= FLASH_CR_PER;
        FLASH->AR = address;
        FLASH->CR |= FLASH_CR_STRT;
        ok = wait_until_done();
        FLASH->CR &= ~FLASH_CR_PER;
    }
    lock();
    return ok;
}

bool flash_program_word(uint32_t address, uint32_t value)
{
    volatile uint16_t *const target = (volatile uint16_t *)address;
    bool ok;

    if ((address % 4U) != 0U)
    {
        return false;
    }

    unlock();
    ok = wait_until_done();
    if (ok)
    {
        /* The F1 programs one 16-bit half-word per write access. */
        FLASH->CR |= FLASH_CR_PG;
        target[0] = (uint16_t)(value & 0xFFFFU);
        ok = wait_until_done();
        if (ok)
        {
            target[1] = (uint16_t)(value >> 16U);
            ok = wait_until_done();
        }
        FLASH->CR &= ~FLASH_CR_PG;
    }
    lock();
    return ok && (*(const volatile uint32_t *)address == value);
}
