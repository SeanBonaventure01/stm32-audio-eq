set(BSP_DISCO_DIR ${BSP_DIR}/Drivers/BSP/STM32F4-Discovery)

add_library(bsp_discovery STATIC
    ${BSP_DISCO_DIR}/stm32f4_discovery.c
)

target_include_directories(bsp_discovery PUBLIC
    ${BSP_DISCO_DIR}
)

# BSP builds on top of the HAL — inherit its public includes.
target_link_libraries(bsp_discovery PUBLIC stm32hal)
