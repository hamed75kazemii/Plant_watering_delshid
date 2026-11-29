#include "app/nvstore.h"

#include <stddef.h>

#include "config/board_config.h"
#include "drivers/flash.h"

#define NVSTORE_MAGIC UINT32_C(0x50574331) /* "PWC1": record layout version 1 */

/* Layout of the page: [0] magic, [1] build stamp. */
static const volatile uint32_t *record(void)
{
    return (const volatile uint32_t *)BOARD_NVSTORE_PAGE_ADDRESS;
}

bool nvstore_get_synced_build(uint32_t *stamp)
{
    if ((stamp == NULL) || (record()[0] != NVSTORE_MAGIC))
    {
        return false;
    }
    *stamp = record()[1];
    return true;
}

bool nvstore_set_synced_build(uint32_t stamp)
{
    return flash_erase_page(BOARD_NVSTORE_PAGE_ADDRESS) &&
           flash_program_word(BOARD_NVSTORE_PAGE_ADDRESS + 4U, stamp) &&
           /* Magic last: an interrupted update leaves no valid record. */
           flash_program_word(BOARD_NVSTORE_PAGE_ADDRESS, NVSTORE_MAGIC);
}
