#include "drivers/i2c.h"

#include "config/board_config.h"
#include "drivers/gpio.h"
#include "drivers/timebase.h"
#include "stm32f1xx.h"

#define I2C_BUS             I2C1
#define I2C_STEP_TIMEOUT_MS 10U
#define I2C_MAX_BUS_HZ      UINT32_C(100000)

static uint32_t s_pclk1_hz;
static uint32_t s_bus_hz;

/* Roughly half a bit time for manual bus clocking; exact value is not critical. */
static void recovery_delay(void)
{
    for (volatile uint32_t i = 0U; i < 40U; ++i)
    {
    }
}

/*
 * A slave that was interrupted in the middle of a byte (MCU reset, glitch)
 * can keep SDA low forever. Clock SCL by hand until it lets go, then send a
 * STOP condition so every device returns to idle.
 */
static void bus_recover(void)
{
    const gpio_config_t open_drain_high =
    {
        .mode = GPIO_MODE_OUTPUT_OPEN_DRAIN,
        .speed = GPIO_SPEED_2_MHZ,
        .initial_high = true
    };

    (void)gpio_init(BOARD_I2C_SCL_PORT, BOARD_I2C_SCL_PIN, &open_drain_high);
    (void)gpio_init(BOARD_I2C_SDA_PORT, BOARD_I2C_SDA_PIN, &open_drain_high);
    recovery_delay();

    for (uint8_t i = 0U; (i < 9U) && !gpio_read(BOARD_I2C_SDA_PORT, BOARD_I2C_SDA_PIN); ++i)
    {
        gpio_write(BOARD_I2C_SCL_PORT, BOARD_I2C_SCL_PIN, false);
        recovery_delay();
        gpio_write(BOARD_I2C_SCL_PORT, BOARD_I2C_SCL_PIN, true);
        recovery_delay();
    }

    /* STOP: SDA rises while SCL is high. */
    gpio_write(BOARD_I2C_SCL_PORT, BOARD_I2C_SCL_PIN, false);
    recovery_delay();
    gpio_write(BOARD_I2C_SDA_PORT, BOARD_I2C_SDA_PIN, false);
    recovery_delay();
    gpio_write(BOARD_I2C_SCL_PORT, BOARD_I2C_SCL_PIN, true);
    recovery_delay();
    gpio_write(BOARD_I2C_SDA_PORT, BOARD_I2C_SDA_PIN, true);
    recovery_delay();
}

static void peripheral_setup(void)
{
    const gpio_config_t alternate_open_drain =
    {
        .mode = GPIO_MODE_AF_OPEN_DRAIN,
        .speed = GPIO_SPEED_2_MHZ,
        .initial_high = true
    };
    const uint32_t pclk1_mhz = s_pclk1_hz / 1000000U;
    uint32_t ccr = s_pclk1_hz / (2U * s_bus_hz);

    if (ccr < 4U)
    {
        ccr = 4U; /* minimum allowed in standard mode */
    }

    bus_recover();

    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    (void)RCC->APB1ENR;

    /* A software reset also clears a BUSY flag latched by pin glitches. */
    I2C_BUS->CR1 = I2C_CR1_SWRST;
    I2C_BUS->CR1 = 0U;

    (void)gpio_init(BOARD_I2C_SCL_PORT, BOARD_I2C_SCL_PIN, &alternate_open_drain);
    (void)gpio_init(BOARD_I2C_SDA_PORT, BOARD_I2C_SDA_PIN, &alternate_open_drain);

    I2C_BUS->CR2 = pclk1_mhz;
    I2C_BUS->CCR = ccr;                 /* standard mode: Thigh = Tlow = CCR * Tpclk1 */
    I2C_BUS->TRISE = pclk1_mhz + 1U;    /* 1000 ns maximum rise time */
    I2C_BUS->CR1 = I2C_CR1_PE;
}

bool i2c_init(uint32_t pclk1_hz, uint32_t bus_hz)
{
    if ((pclk1_hz < 2000000U) || (pclk1_hz > 36000000U) ||
        (bus_hz == 0U) || (bus_hz > I2C_MAX_BUS_HZ))
    {
        return false;
    }
    s_pclk1_hz = pclk1_hz;
    s_bus_hz = bus_hz;
    peripheral_setup();
    return true;
}

/* Wait for a status flag, giving up on an error flag or after the timeout. */
static i2c_status_t wait_for_flag(uint32_t flag)
{
    const uint32_t started_ms = timebase_millis();

    for (;;)
    {
        const uint32_t sr1 = I2C_BUS->SR1;

        if ((sr1 & I2C_SR1_AF) != 0U)
        {
            return I2C_ERR_NACK;
        }
        if ((sr1 & (I2C_SR1_BERR | I2C_SR1_ARLO)) != 0U)
        {
            return I2C_ERR_BUS;
        }
        if ((sr1 & flag) != 0U)
        {
            return I2C_OK;
        }
        if ((uint32_t)(timebase_millis() - started_ms) > I2C_STEP_TIMEOUT_MS)
        {
            return I2C_ERR_TIMEOUT;
        }
    }
}

/* The hardware clears the STOP bit once the stop condition is on the bus. */
static i2c_status_t wait_for_stop(void)
{
    const uint32_t started_ms = timebase_millis();

    while ((I2C_BUS->CR1 & I2C_CR1_STOP) != 0U)
    {
        if ((uint32_t)(timebase_millis() - started_ms) > I2C_STEP_TIMEOUT_MS)
        {
            return I2C_ERR_TIMEOUT;
        }
    }
    return I2C_OK;
}

/* Leave the bus idle and the peripheral usable after any failure. */
static i2c_status_t fail(i2c_status_t status)
{
    I2C_BUS->CR1 &= ~I2C_CR1_POS;

    if (status == I2C_ERR_NACK)
    {
        I2C_BUS->CR1 |= I2C_CR1_STOP;
        I2C_BUS->SR1 = ~I2C_SR1_AF; /* flags are cleared by writing 0 */
        if (wait_for_stop() == I2C_OK)
        {
            return status;
        }
    }
    peripheral_setup();
    return status;
}

static i2c_status_t start_and_address(uint8_t address7, bool read)
{
    i2c_status_t status;

    I2C_BUS->CR1 |= I2C_CR1_START;
    status = wait_for_flag(I2C_SR1_SB);
    if (status != I2C_OK)
    {
        return status;
    }
    I2C_BUS->DR = ((uint32_t)address7 << 1U) | (read ? 1U : 0U);
    return wait_for_flag(I2C_SR1_ADDR);
}

/* ADDR is cleared by reading SR1 followed by SR2. */
static void clear_address_flag(void)
{
    (void)I2C_BUS->SR1;
    (void)I2C_BUS->SR2;
}

static i2c_status_t send_byte(uint8_t value)
{
    const i2c_status_t status = wait_for_flag(I2C_SR1_TXE);

    if (status == I2C_OK)
    {
        I2C_BUS->DR = value;
    }
    return status;
}

/* Select the device and its register pointer; the bus is left held (no STOP). */
static i2c_status_t select_register(uint8_t address7, uint8_t reg)
{
    i2c_status_t status;

    I2C_BUS->CR1 &= ~I2C_CR1_POS;
    status = start_and_address(address7, false);
    if (status != I2C_OK)
    {
        return status;
    }
    clear_address_flag();
    return send_byte(reg);
}

i2c_status_t i2c_mem_write(uint8_t address7, uint8_t reg,
                           const uint8_t *data, size_t length)
{
    i2c_status_t status;

    if ((address7 > 0x7FU) || ((data == NULL) && (length != 0U)) || (s_bus_hz == 0U))
    {
        return I2C_ERR_PARAM;
    }

    status = select_register(address7, reg);
    for (size_t i = 0U; (status == I2C_OK) && (i < length); ++i)
    {
        status = send_byte(data[i]);
    }
    if (status == I2C_OK)
    {
        /* Last byte fully shifted out (and acknowledged) before the STOP. */
        status = wait_for_flag(I2C_SR1_BTF);
    }
    if (status != I2C_OK)
    {
        return fail(status);
    }

    I2C_BUS->CR1 |= I2C_CR1_STOP;
    status = wait_for_stop();
    return (status == I2C_OK) ? I2C_OK : fail(status);
}

/*
 * Master receive following the sequences of the STM32F1 reference manual
 * (RM0008, "Master receiver"): the last bytes need the ACK bit and the STOP
 * request to be programmed ahead of time, differently for 1, 2 and N bytes.
 */
static i2c_status_t receive(uint8_t address7, uint8_t *data, size_t length)
{
    i2c_status_t status;

    I2C_BUS->CR1 |= I2C_CR1_ACK;
    if (length == 2U)
    {
        I2C_BUS->CR1 |= I2C_CR1_POS;
    }

    status = start_and_address(address7, true); /* repeated START */
    if (status != I2C_OK)
    {
        return status;
    }

    if (length == 1U)
    {
        I2C_BUS->CR1 &= ~I2C_CR1_ACK;
        clear_address_flag();
        I2C_BUS->CR1 |= I2C_CR1_STOP;
        status = wait_for_flag(I2C_SR1_RXNE);
        if (status != I2C_OK)
        {
            return status;
        }
        data[0] = (uint8_t)I2C_BUS->DR;
    }
    else if (length == 2U)
    {
        I2C_BUS->CR1 &= ~I2C_CR1_ACK;
        clear_address_flag();
        status = wait_for_flag(I2C_SR1_BTF);
        if (status != I2C_OK)
        {
            return status;
        }
        I2C_BUS->CR1 |= I2C_CR1_STOP;
        data[0] = (uint8_t)I2C_BUS->DR;
        data[1] = (uint8_t)I2C_BUS->DR;
    }
    else
    {
        size_t index = 0U;

        clear_address_flag();
        while ((length - index) > 3U)
        {
            status = wait_for_flag(I2C_SR1_RXNE);
            if (status != I2C_OK)
            {
                return status;
            }
            data[index++] = (uint8_t)I2C_BUS->DR;
        }

        /* Byte N-2 is in DR and N-1 in the shift register: NACK the last one. */
        status = wait_for_flag(I2C_SR1_BTF);
        if (status != I2C_OK)
        {
            return status;
        }
        I2C_BUS->CR1 &= ~I2C_CR1_ACK;
        data[index++] = (uint8_t)I2C_BUS->DR;

        /* Byte N-1 is in DR and N in the shift register: STOP, then read both. */
        status = wait_for_flag(I2C_SR1_BTF);
        if (status != I2C_OK)
        {
            return status;
        }
        I2C_BUS->CR1 |= I2C_CR1_STOP;
        data[index++] = (uint8_t)I2C_BUS->DR;
        data[index] = (uint8_t)I2C_BUS->DR;
    }

    I2C_BUS->CR1 &= ~I2C_CR1_POS;
    return wait_for_stop();
}

i2c_status_t i2c_mem_read(uint8_t address7, uint8_t reg,
                          uint8_t *data, size_t length)
{
    i2c_status_t status;

    if ((address7 > 0x7FU) || (data == NULL) || (length == 0U) || (s_bus_hz == 0U))
    {
        return I2C_ERR_PARAM;
    }

    status = select_register(address7, reg);
    if (status == I2C_OK)
    {
        status = wait_for_flag(I2C_SR1_BTF);
    }
    if (status == I2C_OK)
    {
        status = receive(address7, data, length);
    }
    return (status == I2C_OK) ? I2C_OK : fail(status);
}
