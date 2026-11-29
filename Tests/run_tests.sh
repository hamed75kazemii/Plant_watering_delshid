#!/bin/sh
# Host-side unit tests: the hardware-independent modules are compiled for
# the PC and run there. Register access uses RAM-backed mocks (Tests/mocks).
set -eu
cd "$(dirname "$0")/.."
test_build_dir=$(mktemp -d)
trap 'rm -rf "$test_build_dir"' EXIT HUP INT TERM
host_cc=${HOST_CC:-cc}

# Vendor (CMSIS) headers are included as system headers so that the strict
# warning set applies to this project's code only.
# run_test NAME [extra compiler flags] SOURCES...
run_test()
{
    name=$1
    shift
    "$host_cc" -std=c11 -Wall -Wextra -Werror -Wconversion -Wshadow \
        -DSTM32F103xB -ITests/mocks -IInc \
        -isystem Drivers/CMSIS/Include \
        -isystem Drivers/CMSIS/Device/ST/STM32F1xx/Include \
        "$@" -o "$test_build_dir/$name"
    "$test_build_dir/$name"
}

run_test test_gpio_board Tests/test_gpio_board.c Src/drivers/gpio.c Src/bsp/board.c
run_test test_timebase   Tests/test_timebase.c Src/drivers/timebase.c
run_test test_system     -DUSER_VECT_TAB_ADDRESS \
                         Tests/test_system.c Src/drivers/system.c Src/system_stm32f1xx.c
run_test test_datetime   Tests/test_datetime.c Src/lib/datetime.c
run_test test_button     Tests/test_button.c Src/lib/button.c
run_test test_schedule   Tests/test_schedule.c Src/app/schedule.c Src/lib/datetime.c \
                         Src/config/watering_schedule.c
run_test test_ds1307     Tests/test_ds1307.c Src/devices/ds1307.c Src/lib/datetime.c
run_test test_clock      Tests/test_clock.c Src/app/clock.c Src/lib/datetime.c
run_test test_app        Tests/test_app.c Src/app/app.c Src/app/watering.c \
                         Src/app/schedule.c Src/app/status_led.c \
                         Src/lib/button.c Src/lib/datetime.c
echo "All tests passed"
