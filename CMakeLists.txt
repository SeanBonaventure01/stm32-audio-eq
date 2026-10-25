cmake_minimum_required(VERSION 3.22)

# ── Toolchain ────────────────────────────────────────────────────────────────
# Set a default toolchain file so a plain `cmake ..` works out of the box.
# The user can still override it on the command line:
#   cmake -DCMAKE_TOOLCHAIN_FILE=/path/to/other-toolchain.cmake ..
set(CMAKE_TOOLCHAIN_FILE
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/arm-none-eabi.cmake"
    CACHE PATH "Toolchain file")

# ── Project ──────────────────────────────────────────────────────────────────
project(stm-audio-eq C ASM)

set(CMAKE_C_STANDARD          11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS        OFF)

# ── MCU flags ────────────────────────────────────────────────────────────────
# Cortex-M4F: Thumb-2 ISA, single-precision FPU, hard-float ABI.
# These are used for both compile and link steps (see src/CMakeLists.txt).
set(MCU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

# ── Global compile options ───────────────────────────────────────────────────
add_compile_options(
    ${MCU_FLAGS}
    -fdata-sections          # Place each variable in its own section
    -ffunction-sections      # Place each function in its own section
    -Wall
    -Wextra
    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:Debug>:-g3>
    $<$<CONFIG:Debug>:-gdwarf-2>
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:MinSizeRel>:-Os>
)

# ── Global compile definitions ───────────────────────────────────────────────
add_compile_definitions(
    STM32F407xx                      # Device selector used by CMSIS / HAL headers
    USE_HAL_DRIVER                   # Enables the HAL abstraction layer
    ARM_MATH_CM4                     # Selects the Cortex-M4 CMSIS-DSP code paths
    $<$<CONFIG:Debug>:DEBUG>
)

# ── Shared path variables (used by lib/ subdirectories) ─────────────────────
set(BSP_DIR    ${CMAKE_SOURCE_DIR}/bsp/STM32CubeF4)
set(CONFIG_DIR ${CMAKE_SOURCE_DIR}/config)

# ── Static libraries ─────────────────────────────────────────────────────────
add_subdirectory(lib/stm32hal)
add_subdirectory(lib/cmsis_dsp)
add_subdirectory(lib/freertos)
add_subdirectory(lib/bsp_discovery)
add_subdirectory(lib/tiny-usb)

# ── Application ──────────────────────────────────────────────────────────────
add_subdirectory(src)
