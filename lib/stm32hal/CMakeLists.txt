set(HAL_DIR         ${BSP_DIR}/Drivers/STM32F4xx_HAL_Driver)
set(CMSIS_DEVICE    ${BSP_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx)
set(CMSIS_CORE      ${BSP_DIR}/Drivers/CMSIS/Core)

# All HAL peripheral driver sources. Modules not enabled in
# stm32f4xx_hal_conf.h compile to empty translation units, so unused
# peripherals are automatically dropped by the linker's --gc-sections pass.
file(GLOB HAL_SOURCES CONFIGURE_DEPENDS
    ${HAL_DIR}/Src/*.c
)

# Device-level system initialisation (sets SystemCoreClock, enables FPU, etc.)
list(APPEND HAL_SOURCES
    ${CMSIS_DEVICE}/Source/Templates/system_stm32f4xx.c
)

add_library(stm32hal STATIC ${HAL_SOURCES})

# Public includes are propagated to every target that links stm32hal.
target_include_directories(stm32hal PUBLIC
    ${HAL_DIR}/Inc
    ${HAL_DIR}/Inc/Legacy
    ${CMSIS_DEVICE}/Include
    ${CMSIS_CORE}/Include
    ${CONFIG_DIR}           # stm32f4xx_hal_conf.h lives here
)
