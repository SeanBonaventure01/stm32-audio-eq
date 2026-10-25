set(TINYUSB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/tiny-usb/src)
set(CMSIS_CORE   ${BSP_DIR}/Drivers/CMSIS/Core)
set(CMSIS_DEVICE ${BSP_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx)

set(BSP_FAMILY_DIR ${CMAKE_CURRENT_SOURCE_DIR}/hw/bsp/stm32f4)
set(BSP_BOARD_DIR  ${BSP_FAMILY_DIR}/boards/stm32f407disco)

add_library(tinyusb STATIC
    # Core stack
    ${TINYUSB_DIR}/tusb.c
    ${TINYUSB_DIR}/common/tusb_fifo.c

    # Device stack
    ${TINYUSB_DIR}/device/usbd.c
    ${TINYUSB_DIR}/device/usbd_control.c

    # CDC ACM class
    ${TINYUSB_DIR}/class/cdc/cdc_device.c

    # DWC2 OTG driver (used by STM32F4 OTG_FS and OTG_HS)
    ${TINYUSB_DIR}/portable/synopsys/dwc2/dcd_dwc2.c
    ${TINYUSB_DIR}/portable/synopsys/dwc2/dwc2_common.c

)

target_include_directories(tinyusb PUBLIC
    ${TINYUSB_DIR}
    ${CONFIG_DIR}           # tusb_config.h lives here
)

set(FREERTOS_DIR ${BSP_DIR}/Middlewares/Third_Party/FreeRTOS/Source)

target_include_directories(tinyusb PRIVATE
    ${CMSIS_CORE}/Include
    ${CMSIS_DEVICE}/Include
    ${FREERTOS_DIR}/include
    ${FREERTOS_DIR}/portable/GCC/ARM_CM4F
    ${CONFIG_DIR}           # FreeRTOSConfig.h lives here
)

target_compile_definitions(tinyusb PUBLIC
    BOARD_TUD_RHPORT=0
)

# Pull in HAL headers (stm32f4xx.h etc.) needed by the DWC2 driver.
target_link_libraries(tinyusb PUBLIC stm32hal)
