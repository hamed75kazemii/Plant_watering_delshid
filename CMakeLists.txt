cmake_minimum_required(VERSION 3.22)

# Plant watering controller - STM32F103C8T6 (Blue Pill), bare-metal CMSIS.
# Open this folder in VS Code (STM32CubeIDE / CMake Tools extensions) and
# pick the "Debug" or "Release" preset.

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

set(CMAKE_PROJECT_NAME Plant_watering_delshid)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

project(${CMAKE_PROJECT_NAME} C ASM)
message("Build type: " ${CMAKE_BUILD_TYPE})

add_executable(${CMAKE_PROJECT_NAME})

# Every .c file below Src/ is built: adding a module needs no change here
# (re-run "CMake: Configure" if a new file is not picked up).
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Src/*.c")

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${APP_SOURCES}
    Startup/startup_stm32f103xb.s
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Inc
    Drivers/CMSIS/Include
    Drivers/CMSIS/Device/ST/STM32F1xx/Include
)

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    STM32
    STM32F1
    STM32F103xB
    USER_VECT_TAB_ADDRESS
    $<$<CONFIG:Debug>:DEBUG>
)

target_link_libraries(${CMAKE_PROJECT_NAME} ${TOOLCHAIN_LINK_LIBRARIES})

# Src/app/build_info.c carries the build timestamp that sets the RTC, so it
# must be recompiled on every build. The second OUTPUT is never created,
# which makes this command (and therefore that one object) always out of date.
add_custom_command(
    OUTPUT "${CMAKE_BINARY_DIR}/build_stamp" "${CMAKE_BINARY_DIR}/build_stamp.always"
    COMMAND ${CMAKE_COMMAND} -E touch "${CMAKE_BINARY_DIR}/build_stamp"
    COMMENT "Refreshing build timestamp"
    VERBATIM
)
set_source_files_properties("${CMAKE_SOURCE_DIR}/Src/app/build_info.c" PROPERTIES
    OBJECT_DEPENDS "${CMAKE_BINARY_DIR}/build_stamp"
)

# .hex / .bin next to the .elf, and a size report after every build.
add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${CMAKE_PROJECT_NAME}>
)

# Optional "flash" target: build, then program over ST-Link (SWD).
find_program(STM32_PROGRAMMER_CLI STM32_Programmer_CLI)
if(STM32_PROGRAMMER_CLI)
    add_custom_target(flash
        COMMAND ${STM32_PROGRAMMER_CLI} -c port=SWD -w $<TARGET_FILE:${CMAKE_PROJECT_NAME}> -v -rst
        DEPENDS ${CMAKE_PROJECT_NAME}
        USES_TERMINAL
    )
endif()
