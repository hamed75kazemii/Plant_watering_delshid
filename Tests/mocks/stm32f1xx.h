#ifndef TEST_STM32F1XX_H
#define TEST_STM32F1XX_H

/* Use the real CMSIS layouts and constants, redirecting MMIO only in tests. */
#include "../../Drivers/CMSIS/Device/ST/STM32F1xx/Include/stm32f1xx.h"

extern RCC_TypeDef test_rcc;
extern GPIO_TypeDef test_gpio_a;
extern GPIO_TypeDef test_gpio_b;
extern GPIO_TypeDef test_gpio_c;
extern SysTick_Type test_systick;
extern SCB_Type test_scb;

#undef RCC
#undef GPIOA
#undef GPIOB
#undef GPIOC
#undef SysTick
#undef SCB
#define RCC (&test_rcc)
#define GPIOA (&test_gpio_a)
#define GPIOB (&test_gpio_b)
#define GPIOC (&test_gpio_c)
#define SysTick (&test_systick)
#define SCB (&test_scb)

#endif /* TEST_STM32F1XX_H */
